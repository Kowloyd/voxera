# VOXERA – uputstvo za korišćenje

## Instalacija

| Sistem | Instaler | Gdje se instalira |
|---|---|---|
| macOS 10.13+ (Apple Silicon i Intel) | `VOXERA-x.y.z-macOS.pkg` | AU: `/Library/Audio/Plug-Ins/Components`, VST3: `/Library/Audio/Plug-Ins/VST3`, app: `/Applications` |
| Windows 10/11 x64 | `VOXERA-x.y.z-Windows-x64.exe` | VST3: `C:\Program Files\Common Files\VST3`, app: `C:\Program Files\VOXERA` |
| Linux x64 | `VOXERA-x.y.z-Linux-x64.tar.gz` → `./install.sh` | VST3: `~/.vst3`, app: `~/.local/bin` |

Nakon instalacije pokrenite ponovno skeniranje pluginova u DAW-u. U Logic Pro-u: Instrument slot → AU Instruments → VOXERA Audio → VOXERA.

Korisnički podaci (nikad ih ne briše ni instaler ni update):
`~/Library/Application Support/VOXERA` (macOS), `%APPDATA%\VOXERA` (Windows), `~/.config/VOXERA` (Linux),
sa podfolderima `User Presets`, `User Samples` i `Config`.

## Struktura zvuka

```
Engine 1  Analog ──┐
Engine 2  Sampler ─┼─► filter po endžinu ─► amp envelope ─► pan/width ─► Dry ──────────────┐
Engine 3  Formant ─┘                                                     └► FX Send ─► 16 FX ─┴─► Master filter ─► Master
```

Svaki endžin ima svoj filter (10 tipova), envelope i FX Send (koliko signala ide kroz efekte).
„Global Amp Env“ (Main stranica) daje svim endžinima istu amp envelopu; isključite ga za zasebne envelope.

## Stranice

**Main** – Master filter (tip, cutoff, rezonanca, drive), Voice makroi (*Ooze* zgušnjava: drift, unison detune,
pokret formanata; *Motion* ubrzava LFO 2), centralno polje za morfovanje vokala (X: A-E-I-O-U, Y: bas→sopran,
Engine 3), uključenje endžina, FX (Verb, Echo, Stutter sa prekidačem), Style (Mode: Poly/Mono/Legato/Unison,
Glide, Width), Layer Mixer (volume, pan, width, FX send, oktava, polutonovi, ADSR po endžinu), filter envelope,
arpeggiator i amp envelope.

**Sources** – sve kontrole tri endžina:
- *Analog*: 3 oscilatora (OSC1 promjenljivi talas + PWM + hard sync na OSC2), OSC2 FM iz OSC3, OSC3 oktava,
  sub, šum (bijeli/ružičasti), unison do 8, drift, ring, phase i cross modulacija.
- *Vocal Sampler*: 20 fabričkih vokalnih setova + 2 korisnička slota, A/B morph, start/end, loop sa crossfade-om,
  reverse, round robin; modovi *Classic*, *Granular* (time-stretch: pozicija ne zavisi od visine tona) i
  *Formant Lock* (mijenja visinu tona bez pomjeranja formanata). „Load User Sample“ učitava WAV/AIFF/FLAC.
- *Formant Morph*: sinteza glasa u realnom vremenu – vokal X/Y, pomjeranje formanata, širina, intenzitet,
  pokret, karakter, dah, rezonanca, svjetlina, ekscitacija, vibrato, ensemble (hor).

**Modulation** – 4 LFO-a (8 talasnih oblika uključujući 8-koraka custom, tempo sync, faza, fade-in, retrigger,
one-shot, stereo faza), 3 mod envelope (Env 1 je i filter envelope), matrica sa 16 slotova
(izvor, cilj, iznos, polaritet, kriva) i grafički prikaz ruta.

**Effects** – Serial/Parallel rutiranje, redoslijed 16 slotova i svih 16 efekata: Reverb (Room/Hall/Plate/Ambient),
Stereo Delay, Tape Delay, Chorus, Flanger, Phaser, Saturation, Distortion, Bit Crusher, Stutter/Buffer Shaper
(8 ritmičkih patterna, repeat, gate, reverse, pitch step), Glitch, Analog Drift, Widener, EQ, Compressor, Granular.

**Sequencer** – arpeggiator (Up, Down, Up/Down, Random, As Played, Chord, Octave; sync, swing, gate, oktave,
velocity, hold, retrigger) i 16-koračni modulacioni sekvencer (vrijednost, vjerovatnoća, ratchet ×1–×4, swing,
smooth, dužina) sa 4 memorije patterna (Store/Recall). Izlaz sekvencera je izvor „Step Seq“ u matrici.

**Presets** – 500 fabričkih preseta u 15 kategorija + do 500 korisničkih: pretraga, kategorije, favoriti (zvjezdica),
Load, Save As, Rename, Duplicate, Delete (u korpu), Import/Export (`.voxpreset`), Init Patch.

## Kontrole

- Povlačenje gore/dolje mijenja vrijednost; dvoklik vraća podrazumijevanu vrijednost.
- Desni klik na bilo koju kontrolu: **MIDI Learn**, brisanje MIDI mapiranja, reset.
- Zoom 50–150 % (gornji desni ugao) ili povlačenje ugla prozora.

## MIDI

| Poruka | Funkcija |
|---|---|
| Note on/off, velocity | sviranje (do 32 glasa) |
| Pitch bend | ± Bend Range (podrazumijevano 2 polutona) |
| CC1 mod wheel, CC11 expression, CC74 timbre | izvori u matrici |
| CC64 sustain | sustain pedala |
| Channel / Poly aftertouch | izvori u matrici |
| MPE (uključite „MPE“) | pitch bend, pritisak i CC74 po noti (kanali 2–16) |
| Program Change (+ CC0 bank) | bira fabrički preset 0–499 |
| MIDI Clock | tempo kada host ne šalje tempo (Standalone) |
| Ostali CC | MIDI Learn na bilo koji parametar |

Svi parametri su automatizabilni iz DAW-a.

## Čuvanje sesija

Stanje pluginа (svi parametri, MIDI mapiranja, putanje korisničkih semplova, memorije patterna, zoom) sprema se u
projekat DAW-a. Sesije iz starijih verzija se učitavaju; novi parametri dobijaju podrazumijevane vrijednosti.
