# DeepAmp – digitaler Gitarrenverstärker (VST3)

Ein Amp-Plugin für Metal, gebaut für tiefe Stimmungen und 7-/8-Saiter:
straffer Bass durch einstellbaren "Tight"-Filter vor der Verzerrung, 4-faches Oversampling
(wenig Aliasing), Noise Gate, Clean- und Lead-Kanal, Boxensimulation oder eigene Impulsantwort (IR).

## Bedienung

Oben rechts wählst du die Ansicht. Die Regler der ausgeblendeten Ansichten bleiben aktiv,
sie sind nur versteckt.

| Ansicht | Für wen | Was du siehst |
|---|---|---|
| **EASY** | Einsteiger | Preset, Kanal, Gain, Bass/Mid/Treble, Volume, Gate an/aus, Boost |
| **PRO** | Fortgeschrittene | zusätzlich Input, Gate-Schwelle/-Release, Tight, Presence, Cabinet an/aus, IR laden |
| **EXPERT** | Detailverliebte | zusätzlich Bias, Hardness, Top End, Stage Cut, alle Klangregler-Frequenzen, Power Amp, Cab-Filter |

Maus über einen Regler = Hilfetext. Doppelklick = Standardwert. Mit Strg/Cmd-Klick oder
Zahleneingabe (Doppelklick auf den Wert) lässt sich genau einstellen.

**Schnellstart:** Preset "Machine Chug" oder "8-String Abyss" wählen, Input-Pegel so einstellen, dass
deine Gitarre im DAW-Meter bei ca. -12 dB Spitze liegt, dann Gain und Tone nach Geschmack.

**Tipps für sehr tiefe Stimmungen**
- Klingt es matschig: **Tight** erhöhen (100 → 140 Hz) oder **Boost** einschalten.
- Klingt es dünn: **Tight** senken (z. B. 60–80 Hz), **Bass** hoch, im Expert-Modus **Bass Freq** auf ~80 Hz.
- Zu viel "Fizz": **Top End** (Expert) senken oder **Cab Top** senken.
- Gate hackt Töne ab: **Threshold** senken oder **Release** erhöhen.

## Bauen und installieren

### Weg A: Ohne Compiler auf dem eigenen Rechner (empfohlen für den Einstieg)

GitHub baut das Plugin für dich, für Windows und macOS gleichzeitig. Kostenlos.

1. Konto auf https://github.com anlegen. Oben rechts **+ → New repository**, Namen eingeben
   (z. B. `deepamp`), **Private** reicht, **Create repository**.
2. Auf der leeren Repository-Seite **uploading an existing file** klicken und den **gesamten Inhalt**
   dieses Ordners hineinziehen (die Ordner `Source`, `Assets`, die Datei `CMakeLists.txt` usw.).
3. Der Ordner `.github` ist auf dem Mac im Finder unsichtbar. Falls er fehlt: **Add file → Create new file**,
   als Name `.github/workflows/build.yml` eintippen und den Inhalt der Datei `build-workflow.yml.txt`
   hineinkopieren. Dann **Commit changes**.
4. Oben auf **Actions** klicken. Der Build startet automatisch (ca. 10–20 Minuten).
5. Wenn der Lauf grün ist: anklicken, unten bei **Artifacts** herunterladen:
   `DeepAmp-VST3-Windows` bzw. `DeepAmp-macOS`.

Wenn der Lauf rot ist: Auf den Lauf klicken, den Fehlertext kopieren und mir schicken.

### Weg B: Selbst kompilieren

**Windows**
1. Installieren: [Visual Studio 2022 Community](https://visualstudio.microsoft.com/) (Workload "Desktop-Entwicklung mit C++"),
   [CMake](https://cmake.org/download/) und [Git](https://git-scm.com/).
2. "Developer PowerShell for VS 2022" öffnen, in diesen Ordner wechseln und ausführen:
   ```
   cmake -B build
   cmake --build build --config Release --target DeepAmp_VST3
   ```
   (Beim ersten Mal wird JUCE automatisch heruntergeladen, das dauert.)
3. Ergebnis: `build\DeepAmp_artefacts\Release\VST3\DeepAmp.vst3`

**macOS**
1. Installieren: Xcode (App Store), danach im Terminal `xcode-select --install`, und CMake
   (z. B. `brew install cmake`).
2. Im Terminal in diesen Ordner wechseln:
   ```
   cmake -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --target DeepAmp_VST3 --parallel
   ```
3. Ergebnis: `build/DeepAmp_artefacts/Release/VST3/DeepAmp.vst3` (läuft auf Apple Silicon und Intel).

### Installation

**Windows:** Den Ordner `DeepAmp.vst3` nach `C:\Program Files\Common Files\VST3\` kopieren.

**macOS:** `DeepAmp.vst3` nach `~/Library/Audio/Plug-Ins/VST3/` kopieren. Wenn du die Datei aus dem
Internet (Weg A) geladen hast, im Terminal einmal ausführen:
```
cd ~/Library/Audio/Plug-Ins/VST3
xattr -cr DeepAmp.vst3
codesign --force --deep --sign - DeepAmp.vst3
```
(Das entfernt die Download-Sperre und signiert lokal, sonst blockiert macOS das Plugin.)

**Reaper:** Options → Preferences → Plug-ins → VST → **Re-scan**. Danach auf einem Track bei FX
**VST3: DeepAmp** hinzufügen.

### Reaper-Einrichtung für Gitarre
- Track auf deinen Interface-Eingang stellen, Aufnahme-Scharfschaltung an, **Input Monitoring** an.
- Kleine Puffergröße im Audio-Interface (64–128 Samples) für wenig Latenz. Das Plugin selbst
  verursacht nur wenige Samples zusätzliche Latenz.
- Ein Mono-Track genügt. Das Plugin summiert zu Mono und gibt auf beide Kanäle aus.

## Eigene Boxen (IR)
Im Pro-/Expert-Modus: **LOAD IR** und eine WAV-Datei wählen (Cabinet-IRs gibt es kostenlos und
kommerziell von verschiedenen Anbietern). Die eingebaute Box ist nur ein einfacher Ersatz, mit einer
guten IR klingt es deutlich besser. **CLEAR** schaltet auf die eingebaute Box zurück.

## Wie das Plugin intern aufgebaut ist
Input → Gate → (4x Oversampling: Tight-Filter → Boost → 3 Verzerrerstufen mit Filtern dazwischen →
Klangregelung → Endstufe) → Box/IR → Volume. Code: `Source/AmpEngine.h` (Verstärker),
`Source/Dsp.h` (Filter, Gate), `Source/Parameters.h` (alle Regler und Presets), `Source/PluginEditor.*` (Oberfläche).

## Lizenzen
- **JUCE 8** steht unter AGPLv3 bzw. kommerzieller JUCE-Lizenz. Für den **privaten Gebrauch** ist das unkritisch.
  Wenn du das Plugin **weitergeben oder verkaufen** willst, musst du die JUCE-Lizenzbedingungen prüfen.
- Schriften: *Metal Mania* und *Bebas Neue*, jeweils SIL Open Font License (siehe `Assets/OFL-*.txt`).
