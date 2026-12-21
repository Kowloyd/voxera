# VOXERA – Hybrid Vocal Synthesizer

Nezavisan, originalan VST3 / AU / Standalone instrument (C++17, JUCE 8, CMake). Inspirisan opštim konceptom
hibridnih vokalnih sintisajzera; nikakav kod, semplovi, preseti ni grafika drugih proizvoda nisu korišćeni.

## Gradnja

| Platforma | Komanda |
|---|---|
| macOS (Universal arm64 + x86_64: AU, VST3, Standalone) | `scripts/build_macos.sh` |
| Windows 10/11 x64 (VST3, Standalone) | `scripts\build_windows.bat` |
| Linux x64 (VST3, Standalone) | `scripts/build_linux.sh` |

CMake sam preuzima JUCE 8.0.4 (ili `-DVOXERA_JUCE_PATH=/put/do/JUCE`). GitHub Actions (`.github/workflows/build.yml`)
gradi sve tri platforme, pušta testove i na macOS-u radi `auval`. Binarne datoteke dolaze kao CI artefakti.

## Arhitektura

```
Source/
  Core/            Params (jedna tabela, ~530 parametara), Transport/MIDI tipovi
  DSP/             PolyBLEP oscilatori, ADSR, smoothing, delay linije
  Filters/         TPT SVF (LP12/24/36, HP, BP, Notch, SV morph), ladder, formant banka, vokalni rezonator
  Engines/         AnalogEngine · VocalSampleEngine (multisample, loop xfade, reverse, granular, Formant Lock) · FormantEngine
  Modulation/      4 LFO-a (8 talasnih oblika, sync, fade, one-shot, stereo faza), mod matrica 16 slotova
  Effects/         16 efekata + serijsko/paralelno rutiranje, 16 slotova redoslijeda
  Arpeggiator/     7 modova, host sync, swing, hold, retrigger
  Sequencer/       16 koraka: vrijednost, vjerovatnoća, ratchet, swing, smooth, 4 memorije patterna
  Synth/           Voice (3 endžina, filteri, envelope) · Synth (32 glasa, stealing, mono/legato/unison, MPE)
  Presets/         JSON format sa verzijom, 500 fabričkih preseta, PresetManager (save/load/rename/delete/
                   duplicate/import/export/favourite/search/kategorije)
  SampleManager/   asinhrono učitavanje WAV/AIFF/FLAC (16/24/32f) van audio niti, lock-free objava
  MIDI/            MIDI Learn, CC mapiranje
  GUI/             LookAndFeel, kontrole vezane za parametre, stranice Main/Sources/Modulation/Effects/Sequencer/Presets
Tests/             CoreTests (24 testa, ~640 provjera) + alati (ComputeTrims, ExportFactory, GuiSnapshot)
```

DSP jezgro nema JUCE zavisnost (`voxera_core`) i testira se nezavisno: `ctest`.

## Podaci korisnika

`<app data>/VOXERA/{User Presets, User Samples, Config}` – instalacije i update ih nikad ne diraju.
Fabrički preseti se generišu deterministički u kodu, pa se ne mogu prepisati.

## Status (iskreno)

Provjereno: DSP jezgro kompajlira bez upozorenja, svi testovi prolaze (i pod ASan/UBSan); svih 500 preseta
proizvode čist zvuk u konzistentnoj glasnoći; VST3 se kompajlira i linkuje na Linuxu; GUI je renderovan.

Nije provjereno u ovom okruženju: Windows/macOS build, AU validacija, testovi u Logic/Ableton/Cubase/FL/Reaper
(CI i ručni testovi u DAW-u su sljedeći korak). Fabrički vokalni semplovi su sintetizovani originalni sadržaj
(model glasa), a ne snimljeni pjevači – za snimljene glasove učitajte vlastite fajlove u User slotove.

## Licence

VOXERA kod: vaš. JUCE: AGPLv3 ili komercijalna JUCE licenca. Font Inter: SIL OFL 1.1 (`Resources/Fonts/OFL.txt`).
