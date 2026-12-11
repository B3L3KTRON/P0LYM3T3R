<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/logo-dark.svg">
  <img src="assets/logo-light.svg" alt="P0LYM3T3R" width="520">
</picture>

**Euklidischer Polymeter-/Polyrhythmus-Sequencer mit 4 Voices**: interne Klangerzeugung, eigene Samples und MIDI-Out. Inspiriert von Alkmans *Euclidean Sequencer* (Max for Live), gebaut als eigenständiges Instrument.

> Status: **Web-Prototyp (build 0.3)**. Die native Mac-Version (JUCE, Standalone + AU/VST3) ist in Planung.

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

## Roadmap: native Mac-Version

- [ ] JUCE-Projekt: **Standalone-App + AU/VST3** (MIDI-Effekt und Instrument) aus einer Codebasis
- [ ] Sequencer sample-genau im Audio-Thread; im Plugin synchron zum Host-Transport (PPQ)
- [ ] Virtueller **CoreMIDI-Port**: Voices ohne Buffer-Latenz an DAW oder Hardware
- [ ] MIDI-Clock senden und empfangen
- [ ] Sampler-Engine: Streaming, Choke-Gruppen, Pitch/Start/Reverse, Hüllkurve
- [ ] Erweiterungen: 8 Voices, Step-Wahrscheinlichkeit, Accent-Ebene, Preset-Morphing
- [ ] Presets mit Sample-Referenzen und Kopie im Projektordner
- [ ] Ziel: macOS 14+, Apple Silicon nativ

## Struktur

```
web/index.html      Web-Prototyp (eigenständig, eine Datei)
assets/             Logo (hell/dunkel), App-Icon
```
