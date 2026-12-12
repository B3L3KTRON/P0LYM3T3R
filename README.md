<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/logo-dark.svg">
  <img src="assets/logo-light.svg" alt="P0LYM3T3R" width="520">
</picture>

**Euklidischer Polymeter-/Polyrhythmus-Sequencer mit 4 Voices**: interne Klangerzeugung, eigene Samples und MIDI-Out. Inspiriert von Alkmans *Euclidean Sequencer* (Max for Live), gebaut als eigenständiges Instrument.

> Status: **native Version 0.1** (JUCE: Standalone-App, AU, VST3) und **Web-Prototyp build 0.3**.

[![build](https://github.com/B3L3KTRON/p0lym3t3r/actions/workflows/build.yml/badge.svg)](https://github.com/B3L3KTRON/p0lym3t3r/actions/workflows/build.yml)

---

## Prinzip

Ein euklidischer Rhythmus `E(k, n)` verteilt **k Events so gleichmäßig wie möglich auf n Steps**. Das entspricht dem Bjorklund-Algorithmus, der auf Euklids ggT-Verfahren zurückgeht. Viele traditionelle Rhythmen sind solche Muster:

| Muster | Steps | Bekannt als |
|---|---|---|
| `E(3,8)` | `x..x..x.` | Tresillo |
| `E(5,8)` | `x.xx.xx.` | Cinquillo |
| `E(7,16)` | `x..x.x.x..x.x.x.` | Samba-Figuren |

Mit Rotation verschiebt man das Muster. Mit unterschiedlichen Längen und Raten pro Voice entstehen **Polymeter** (gleiche Step-Dauer, verschiedene Zykluslängen) oder **Polyrhythmen** (jeder Zyklus füllt genau einen Takt).

Implementierung: Step `s` ist ein Treffer, wenn `(s·k) mod n < k`. Danach wird um `rot` rotiert. Das ergibt dieselbe Halskette wie Bjorklund, bis auf die Rotation.

## Funktionen

**Pro Voice (A–D)**
- Steps 1–32, Events, Rotation
- Rate: Clock-Divider/-Multiplier inklusive krummer Verhältnisse (1/4× … 2/3× … 4/3× … 4×)
- Gate (bis „hold“), Swing, Velocity pro Step (Ziehen in der Leiste, Shift = alle Steps)
- Richtung: vorwärts · rückwärts · ping-pong · zufall
- Klang: Kick, Snare, Hi-Hat, Clap, Rim, Pluck, Bass, FM Bell oder **Sample**
- Sample: Laden per Button oder Drag & Drop (WAV, AIFF/AIFC inklusive 24 Bit, MP3, FLAC, OGG, M4A), Tune ±24 st, Startpunkt, Reverse, MEL-Modus (Sample folgt Skala/Arp)
- Arpeggiator (up / down / up-dn / rnd) über 1–4 Oktaven mit Scale-Folding
- eigener Würfel pro Voice

**Global**
- Polymeter / Polyrhythmus, BPM, Re-Sync
- Skala, Grundton, Transpose
- Delay-Send (punktierte Achtel), Master
- MIDI-Out: Voice A–D auf Kanal 1–4 (Web-MIDI)
- 8 Preset-Slots, Export als JSON
- großer Würfel: würfelt alle Voices

**Shortcuts:** `Leertaste` startet/stoppt.

## Architektur (Web-Prototyp)

| Bereich | Umsetzung |
|---|---|
| Clock | Lookahead-Scheduler (100 ms), Takt aus einem **Web Worker**: stabil auch bei voller UI und im Hintergrund-Tab |
| Audio | Web Audio API; Velocity in der Hüllkurve, feste Dry/FX-Busse, Delay mit Tiefpass im Feedback, Kompressor auf dem Master |
| Rendering | Ringe und Leisten werden pro Voice nur bei Änderung neu gezeichnet; Playheads sind bewegte Marker; Velocity-Balken per `transform` |
| Samples | `decodeAudioData` mit eigenem AIFF/AIFC-Fallback-Decoder; Peaks werden einmal berechnet; Speicherung in IndexedDB |

Starten: `web/index.html` im Browser öffnen (Chrome, Safari oder Firefox). Es ist kein Build-Schritt nötig.

## Native Version (JUCE)

| | |
|---|---|
| Formate | Standalone-App, AU (Instrument), VST3 – Universal Binary (Apple Silicon + Intel), macOS 11+ |
| Timing | Engine zustandslos über der Beat-Achse: sample-genau, blockgrößen-unabhängig, im Plugin synchron zum Host-Transport (PPQ, Loops, Locate) |
| Klang | 8 interne Klänge + Sampler pro Voice (Tune, Start, Reverse, MEL), Delay-Send, Soft-Limiter |
| MIDI | Voices A–D auf Kanal 1–4 an den Host; Standalone zusätzlich als **virtueller CoreMIDI-Port „P0LYM3T3R“** |
| Ausgang | Audio + MIDI · nur Audio · nur MIDI |
| State | alle Parameter automatisierbar; Velocities und Sample-Pfade im Projekt gespeichert |
| CPU | ca. 0,2 % eines Kerns für 4 Voices (Render-Test, 60 s Audio) |

### Bauen

Voraussetzung: CMake ≥ 3.22, Xcode-Command-Line-Tools (macOS). JUCE 8.0.4 wird automatisch geladen.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release   # ohne Ninja: -G Xcode
cmake --build build --target P0LYM3T3R_All
ctest --test-dir build --output-on-failure
```

Ergebnisse liegen in `build/P0LYM3T3R_artefacts/Release/` (`Standalone/P0LYM3T3R.app`, `AU/…component`, `VST3/…vst3`).
Plugins installieren: `.component` nach `~/Library/Audio/Plug-Ins/Components/`, `.vst3` nach `~/Library/Audio/Plug-Ins/VST3/`.

Fertige Builds erzeugt GitHub Actions bei jedem Push (Tab **Actions** → letzter Lauf → Artefakt *P0LYM3T3R-macOS*). Sie sind nur ad-hoc signiert: beim ersten Start Rechtsklick → Öffnen, oder `xattr -dr com.apple.quarantine <Pfad>`.

### Tests

- `p0ly_tests`: Muster, Gleichverteilung für alle E(k,n) bis 32, Richtungen, Polymeter/Polyrhythmus, Rate, Swing, Blockgrößen-Invarianz (300 Zufallskonfigurationen), Host-Sprünge
- `p0ly_render_test`: echter Prozessor headless – Pegel, Kicks sample-genau auf den Beats bei Blockgrößen 64/256/333/1024, Stop → All-Notes-Off, Sample-Wiedergabe, State-Roundtrip, CPU-Messung

## Roadmap

- [x] JUCE-Projekt: **Standalone-App + AU/VST3** aus einer Codebasis
- [x] Sequencer sample-genau im Audio-Thread; im Plugin synchron zum Host-Transport (PPQ)
- [x] Virtueller **CoreMIDI-Port** im Standalone
- [ ] MIDI-Clock senden und empfangen
- [x] Sampler: Pitch, Start, Reverse, Gate/Hold
- [ ] Sampler: Streaming langer Dateien, Choke-Gruppen, Hüllkurve
- [ ] Erweiterungen: 8 Voices, Step-Wahrscheinlichkeit, Accent-Ebene, Preset-Morphing
- [ ] Preset-Browser; Samples zusätzlich in den Projektordner kopieren
- [ ] Eingehendes MIDI: Transpose per Taste, Start/Stop per Note
- [x] Apple Silicon nativ (Universal Binary)

## Struktur

```
Source/core/        Euclid.h (Engine, ohne JUCE), Music.h (Skalen, Arp, Klänge)
Source/dsp/         SoundEngine.h (Klangerzeugung, Sampler, Delay)
Source/ui/          Look.h (LookAndFeel), Components.h (Ringe, Module, Leisten)
Source/             PluginProcessor, PluginEditor
tests/              Engine- und Render-Tests
web/index.html      Web-Prototyp (eigenständig, eine Datei)
assets/             Logo (hell/dunkel), App-Icon
.github/workflows/  macOS- und Linux-Builds
```
