#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <thread>
#include <atomic>
#include <csignal>
#include <iostream>
#include <fstream>
#include <sstream>
#include <cmath>

static std::atomic<bool> gRunning { true };
static void onSig (int) { gRunning = false; juce::MessageManager::getInstance()->stopDispatchLoop(); }

class HeadlessHost : public juce::AudioIODeviceCallback {
public:
    ContemPlate300AudioProcessor proc;
    juce::AudioDeviceManager dm;
    std::atomic<float> inL { 0.0f }, inR { 0.0f }, outL { 0.0f }, outR { 0.0f };
    juce::CriticalSection lock;

    HeadlessHost() {
        juce::AudioProcessor::BusesLayout bl;
        bl.inputBuses.add (juce::AudioChannelSet::stereo());
        bl.outputBuses.add (juce::AudioChannelSet::stereo());
        proc.setBusesLayout (bl);
        proc.enableAllBuses();

        dm.initialise (2, 2, nullptr, true);
        for (auto* t : dm.getAvailableDeviceTypes()) {
            t->scanForDevices();
            for (auto& n : t->getDeviceNames (false)) {
                if (t->getTypeName() == "JACK" ) {
                    dm.setCurrentAudioDeviceType (t->getTypeName(), true);
                    juce::AudioDeviceManager::AudioDeviceSetup s;
                    s.inputDeviceName = t->getDeviceNames (true).contains (n) ? n : juce::String();
                    s.outputDeviceName = n;
                    s.sampleRate = 48000.0;
                    s.bufferSize = 512;
                    s.useDefaultInputChannels = false;
                    s.useDefaultOutputChannels = false;
                    s.inputChannels.clear();  s.inputChannels.setRange (0, 2, true);
                    s.outputChannels.clear(); s.outputChannels.setRange (0, 2, true);
                    dm.setAudioDeviceSetup (s, true);
                    break;
                }
            }
        }
        int initProg = 0;
        { std::ifstream pf ("/home/rasmus/lexicon300/last_program.txt"); if (pf >> initProg) {} }
        proc.setCurrentProgram (juce::jlimit (0, juce::jmax (0, proc.getNumPrograms() - 1), initProg));
        proc.prepareToPlay (48000.0, 512); dm.addAudioCallback (this);
    }

    ~HeadlessHost() override { dm.removeAudioCallback (this); dm.closeAudioDevice(); }
    void audioDeviceAboutToStart (juce::AudioIODevice* dev) override { const juce::ScopedLock sl (lock); proc.prepareToPlay (dev->getCurrentSampleRate(), dev->getCurrentBufferSizeSamples()); }
    void audioDeviceStopped() override { const juce::ScopedLock sl (lock); proc.releaseResources(); }

    void audioDeviceIOCallbackWithContext (const float* const* inCh, int numIn, float* const* outCh, int numOut, int numSamples, const juce::AudioIODeviceCallbackContext&) override {
        const juce::ScopedLock sl (lock);
        juce::AudioBuffer<float> buf (2, numSamples);
        buf.clear();
        float pInL = 0.0f, pInR = 0.0f, pOutL = 0.0f, pOutR = 0.0f;
        for (int ch = 0; ch < juce::jmin (2, numIn); ++ch) {
            if (inCh[ch] != nullptr) {
                buf.copyFrom (ch, 0, inCh[ch], numSamples);
                for (int i = 0; i < numSamples; ++i) {
                    float v = std::abs (inCh[ch][i]);
                    if (ch == 0) pInL = juce::jmax (pInL, v); else pInR = juce::jmax (pInR, v);
                }
            }
        }
        juce::MidiBuffer midi;
        proc.processBlock (buf, midi);
        for (int ch = 0; ch < numOut; ++ch) {
            if (outCh[ch] != nullptr) {
                if (ch < 2) {
                    std::memcpy (outCh[ch], buf.getReadPointer (ch), sizeof (float) * (size_t) numSamples);
                    for (int i = 0; i < numSamples; ++i) {
                        float v = std::abs (outCh[ch][i]);
                        if (ch == 0) pOutL = juce::jmax (pOutL, v); else pOutR = juce::jmax (pOutR, v);
                    }
                } else {
                    std::memset (outCh[ch], 0, sizeof (float) * (size_t) numSamples);
                }
            }
        }
        inL.store (pInL); inR.store (pInR); outL.store (pOutL); outR.store (pOutR);
    }

    juce::String getMetersJson() {
        return "{\"inL\":" + juce::String(inL.load(), 4) + ",\"inR\":" + juce::String(inR.load(), 4) +
               ",\"outL\":" + juce::String(outL.load(), 4) + ",\"outR\":" + juce::String(outR.load(), 4) +
               ",\"cpu\":" + juce::String(dm.getCpuUsage() * 100.0, 1) + ",\"ver\":\"12.5.17\"}";
    }

    juce::String getStateJson() {
        juce::DynamicObject::Ptr root = new juce::DynamicObject();
        root->setProperty ("program", proc.getCurrentProgram());
        juce::Array<juce::var> progs;
        for (int i = 0; i < proc.getNumPrograms(); ++i) progs.add (proc.getProgramName (i));
        root->setProperty ("programs", progs);
        juce::Array<juce::var> params;
        for (auto* p : proc.getParameters()) {
            if (auto* pid = dynamic_cast<juce::AudioProcessorParameterWithID*> (p)) {
                juce::DynamicObject::Ptr po = new juce::DynamicObject();
                po->setProperty ("id", pid->paramID); po->setProperty ("name", pid->getName (24));
                po->setProperty ("norm", pid->getValue()); po->setProperty ("text", pid->getCurrentValueAsText());
                params.add (juce::var (po.get()));
            }
        }
        root->setProperty ("params", params);
        root->setProperty ("inL", inL.load()); root->setProperty ("inR", inR.load());
        root->setProperty ("outL", outL.load()); root->setProperty ("outR", outR.load());
        root->setProperty ("cpu", dm.getCpuUsage() * 100.0);
        if (auto* dev = dm.getCurrentAudioDevice()) { root->setProperty ("device", dev->getName()); root->setProperty ("sr", dev->getCurrentSampleRate()); root->setProperty ("buf", dev->getCurrentBufferSizeSamples()); }
        return juce::JSON::toString (juce::var (root.get()), false);
    }

    void setParam (const juce::String& id, float norm) { if (auto* p = proc.apvts.getParameter (id)) { float c = juce::jlimit (0.0f, 1.0f, norm); proc.apvts.getParameterAsValue (id).setValue (p->convertFrom0to1 (c)); p->setValueNotifyingHost (c); } }
    void setProgram (int idx) { if (idx >= 0 && idx < proc.getNumPrograms()) proc.setCurrentProgram (idx); }
    void setBuf (int sz) { auto s = dm.getAudioDeviceSetup(); s.bufferSize = sz; dm.setAudioDeviceSetup (s, true); }
};

static juce::String getQueryParam (const juce::String& path, const juce::String& key) {
    auto q = path.fromFirstOccurrenceOf ("?", false, false);
    for (auto& pair : juce::StringArray::fromTokens (q, "&", "")) if (pair.startsWith (key + "=")) return juce::URL::removeEscapeChars (pair.fromFirstOccurrenceOf ("=", false, false));
    return {};
}

static void runHttpServer (HeadlessHost& host, int port) {
    int srv = ::socket (AF_INET, SOCK_STREAM, 0);
    int opt = 1; setsockopt (srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof (opt));
    sockaddr_in addr {}; addr.sin_family = AF_INET; addr.sin_addr.s_addr = INADDR_ANY; addr.sin_port = htons ((uint16_t) port);
    if (::bind (srv, (sockaddr*) &addr, sizeof (addr)) < 0) return;
    ::listen (srv, 16);
    while (gRunning.load()) {
        fd_set fds; FD_ZERO (&fds); FD_SET (srv, &fds); timeval tv { 0, 200000 };
        if (select (srv + 1, &fds, nullptr, nullptr, &tv) <= 0) continue;
        int cli = ::accept (srv, nullptr, nullptr);
        if (cli < 0) continue;
        char buf[4096] {}; ssize_t n = ::read (cli, buf, sizeof (buf) - 1);
        if (n > 0) {
            auto parts = juce::StringArray::fromTokens (juce::String (buf, (size_t) n).upToFirstOccurrenceOf ("\r\n", false, false), " ", "");
            juce::String path = parts.size() > 1 ? parts[1] : "/";
            juce::String body, ctype = "application/json";
            if (path.startsWith ("/api/meters")) body = host.getMetersJson();
            else if (path.startsWith ("/api/diag")) body = host.proc.getRandomHallDiagJson();
            else if (path.startsWith ("/api/state")) body = host.getStateJson();
            else if (path.startsWith ("/api/param")) { host.setParam (getQueryParam (path, "id"), getQueryParam (path, "val").getFloatValue()); body = "{\"ok\":true}"; }
            else if (path.startsWith ("/api/program")) { host.setProgram (getQueryParam (path, "idx").getIntValue()); body = "{\"ok\":true}"; }
            else if (path.startsWith ("/api/save")) { juce::String nm = getQueryParam (path, "name").trim(); if (nm.isNotEmpty()) host.proc.saveUserPreset (nm); body = "{\"ok\":true}"; }
            else if (path.startsWith ("/api/buf")) { int sz = getQueryParam (path, "sz").getIntValue(); host.setBuf (sz); if (sz == 8 || sz == 16 || sz == 32 || sz == 64 || sz == 128 || sz == 256 || sz == 512 || sz == 1024) { juce::String cmd = "(/home/rasmus/lexicon300/set_buf.sh " + juce::String (sz) + ") &"; ::system (cmd.toRawUTF8()); } body = "{\"ok\":true}"; }
            else if (path.startsWith ("/api/reboot")) { body = "{\"ok\":true}"; ::system ("(sleep 1 && sudo /sbin/reboot) &"); }
            else if (path == "/tank" || path.startsWith ("/tank?")) { ctype = "text/html; charset=utf-8"; std::ifstream f ("/home/rasmus/lexicon300/tank.html"); std::stringstream ss; ss << f.rdbuf(); body = ss.str(); }
            else if (path.startsWith ("/api/tank/set")) { auto k = getQueryParam (path, "k").toStdString(); float v = getQueryParam (path, "v").getFloatValue(); bool ok = HallTankConfig::global().setByName (k, v); if (ok) HallTankConfig::global().saveToFile(); body = ok ? "{\"ok\":true}" : "{\"ok\":false}"; }
            else if (path.startsWith ("/api/tank/reset")) { HallTankConfig::global().resetDefaults(); HallTankConfig::global().saveToFile(); body = HallTankConfig::global().toJson(); }
            else if (path.startsWith ("/api/tank")) { body = HallTankConfig::global().toJson(); }
            else { ctype = "text/html; charset=utf-8"; std::ifstream f ("/home/rasmus/lexicon300/index.html"); std::stringstream ss; ss << f.rdbuf(); body = ss.str(); }
            juce::String hdr = "HTTP/1.1 200 OK\r\nContent-Type: " + ctype + "\r\nContent-Length: " + juce::String (body.getNumBytesAsUTF8()) + "\r\nConnection: close\r\n\r\n";
            ::write (cli, hdr.toRawUTF8(), hdr.getNumBytesAsUTF8());
            ::write (cli, body.toRawUTF8(), body.getNumBytesAsUTF8());
        }
        ::close (cli);
    }
    ::close (srv);
}

int main (int argc, char* argv[]) {
    std::signal (SIGINT, onSig); std::signal (SIGTERM, onSig);
    int port = argc > 1 ? std::atoi (argv[1]) : 8080;
    juce::ScopedJuceInitialiser_GUI juceInit;
    HeadlessHost host;
    std::thread httpThread ([&] { runHttpServer (host, port); });
    juce::MessageManager::getInstance()->runDispatchLoop();
    httpThread.join();
    return 0;
}
