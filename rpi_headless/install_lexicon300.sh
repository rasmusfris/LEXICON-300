#!/bin/bash
set -e
sudo systemctl disable --now e9tuner.service 2>/dev/null || true
sudo apt-get update && sudo apt-get install -y build-essential cmake git libasound2-dev libfreetype6-dev
mkdir -p ~/lexicon300 && cp -R /boot/firmware/RPI_3B+/* ~/lexicon300/ && cd ~/lexicon300
if [ ! -f ./lexicon300-headless ]; then
  sudo sed -i 's/CONF_SWAPSIZE=.*/CONF_SWAPSIZE=2048/' /etc/dphys-swapfile && sudo /etc/init.d/dphys-swapfile restart || true
  cmake -S rpi_headless -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release -j1
  cp build/lexicon300-headless_artefacts/Release/lexicon300-headless ./lexicon300-headless
fi
chmod +x ./lexicon300-headless
sudo tee /etc/systemd/system/lexicon300.service > /dev/null << 'UNIT'
[Unit]
Description=Lexicon 300 Rich Plate Headless Reverb Server
After=network.target sound.target
[Service]
Type=simple
User=rasmus
WorkingDirectory=/home/rasmus/lexicon300
ExecStart=/home/rasmus/lexicon300/lexicon300-headless 8080
Restart=always
RestartSec=2
[Install]
WantedBy=multi-user.target
UNIT
sudo systemctl daemon-reload && sudo systemctl enable --now lexicon300.service
echo "Ready! Open http://lexicon300.local:8080"
