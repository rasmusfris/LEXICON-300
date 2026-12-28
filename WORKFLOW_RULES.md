# ContemPlate300 — Ufravigelige Arbejdsregler

1. **Totalforbud mod wildcards og bred fil-søgning:**
   * `glob`, `rglob`, `find`, `*` og delvise filnavnsmatch er **strengt forbudt**.
   * Enhver fil åbnes udelukkende med sin fulde, eksakte sti.
   * Godkendte reference-ROM'er:
     * `/Users/rasmus/Desktop/GitHub/ContemPlate300/EPROM_bins/Version 3.x/U22_300L_v3.50.bin`
     * `/Users/rasmus/Desktop/GitHub/ContemPlate300/EPROM_bins/Version 3.x/U23_300L_v3.50.bin`
     * `/Users/rasmus/Desktop/GitHub/ContemPlate300/EPROM_bins/Version 3.x/U22_M300_v3.00.bin`
     * `/Users/rasmus/Desktop/GitHub/ContemPlate300/EPROM_bins/Version 3.x/U23_M300_v3.00.bin`
2. **Streng 3-trins tilstandsmaskine (`DIAG` -> `SPEC` -> `PATCH`):**
   * **`STATE: DIAG`:** 100 % read-only udlæsning. Nul filændringer i kildekode.
   * **`STATE: SPEC`:** Komplet teknisk specifikation med eksakte ROM-adresser og tabeller. Nul kodeændringer før brugerens `OK`.
   * **`STATE: PATCH`:** Udføres kun efter godkendt `SPEC`. Én samlet bash-blok med `assert`-validering og `deploy_shuttle.sh`.
3. **100 % ROM-forankring — absolut forbud mod gæt og estimater:**
   * Der må **aldrig** opfindes formler, frekvenser, dybder, multiplikatorer eller skaleringsfaktorer.
   * Enhver parameter og DSP-kobling skal henvise direkte til en verificeret adresse/opslagstabel i ROM'erne (`U22` / `U23`).
4. **Fuld ROM-gennemgang før ændringer (spring intet over):**
   * Hele den relevante ROM-blok og alle tilhørende parametre skal udlæses og verificeres end-to-end i `STATE: DIAG`, før der opstilles en `STATE: SPEC`.
   * Ingen delvise justeringer eller eksperimentelle ændringer på tværs af en motors grundklang.
5. **Fast layout — kodeblok altid nederst:**
   * Enhver bash/python-kommando placeres **altid** helt nederst i svaret som sidste element.
6. **Ren, direkte kommunikation:**
   * Ingen gentagne undskyldninger eller fyldtekst.
