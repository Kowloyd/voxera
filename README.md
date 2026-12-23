# VOXERA – Hybrid Vocal Synthesizer

Nezavisan, originalan VST3 / AU / Standalone instrument (C++17, JUCE 8, CMake) za macOS, Windows i Linux.
Inspirisan opštim konceptom hibridnih vokalnih sintisajzera; nikakav kod, semplovi, preseti ni grafika
drugih proizvoda nisu korišćeni.

![VOXERA – Main](docs/images/voxera_gui_main.png)

| Sources | Modulation | Effects |
|---|---|---|
| ![](docs/images/voxera_gui_sources.png) | ![](docs/images/voxera_gui_modulation.png) | ![](docs/images/voxera_gui_effects.png) |
| **Sequencer** | **Presets** | |
| ![](docs/images/voxera_gui_sequencer.png) | ![](docs/images/voxera_gui_presets.png) | |

Uputstvo: [docs/USER_GUIDE.md](docs/USER_GUIDE.md) · Izmjene: [CHANGELOG.md](CHANGELOG.md)

## Gradnja

| Platforma | Komanda | Rezultat |
|---|---|---|
| macOS 10.13+ (Universal arm64 + x86_64) | `scripts/build_macos.sh` | AU, VST3, Standalone |
| Windows 10/11 x64 | `scripts\build_windows.bat` | VST3, Standalone |
| Linux x64 | `scripts/build_linux.sh` | VST3, Standalone |

Potrebno: CMake 3.22+, Xcode (macOS) / Visual Studio 2022 (Windows) / GCC ili Clang (Linux).
CMake sam preuzima JUCE 8.0.4 (ili `-DVOXERA_JUCE_PATH=/put/do/JUCE`).
Plug-inovi su u `build/VOXERA_artefacts/Release/`.

## Instaleri

| Platforma | Komanda (posle builda) | Izlaz |
|---|---|---|
| macOS | `installer/macos/make_installer.sh` | `dist/VOXERA-<ver>-macOS.pkg` |
| Windows | `iscc /DAppVersion=1.0.0 installer\windows\voxera.iss` | `dist\VOXERA-<ver>-Windows-x64.exe` |
| Linux | `installer/linux/make_package.sh` | `dist/VOXERA-<ver>-Linux-x64.tar.gz` |

macOS instaler potpisuje i notarizuje kada su postavljene varijable `DEVELOPER_ID_APP`, `DEVELOPER_ID_INSTALLER`
i `NOTARY_APPLE_ID` / `NOTARY_TEAM_ID` / `NOTARY_PASSWORD` (Apple Developer nalog). Bez njih pravi nepotpisan
paket koji radi na vašem Macu (prvo otvaranje: desni klik → Open).

## Validacija i CI

- `ctest` – 24 testa / 639 provjera DSP jezgra (oscilatori, filteri, envelope, formanti, semplovi, MIDI, MPE,
  modulacija, arp/sekvencer, efekti, preseti, glasnoća svih 500 preseta).
- `scripts/run_pluginval.sh` – Tracktion pluginval za VST3, a na macOS-u i `auval` + pluginval za AU.
- `.github/workflows/build.yml` – build + testovi + validacija na Windows / macOS (Universal) / Linux.
- `.github/workflows/release.yml` – pokreće se samo na tag `v*` (ili ručno): build, validacija, instaleri,
  opcionalno potpisivanje (GitHub secrets, vidi zaglavlje fajla) i draft GitHub Release sa instalerima.

Izdavanje verzije: `git tag v1.0.0 && git push origin v1.0.0`.

## Arhitektura

```
Source/
  Core/            Params (jedna tabela, ~530 parametara), Transport/MIDI tipovi
  DSP/             PolyBLEP oscilatori, ADSR, smoothing, delay linije
  Filters/         TPT SVF (LP12/24/36, HP, BP, Notch, SV morph), ladder, formant banka, vokalni rezonator
  Engines/         AnalogEngine · VocalSampleEngine (multisample, loop xfade, reverse, granular, Formant Lock) · FormantEngine
  Modulation/      4 LFO-a, mod matrica 16 slotova
  Effects/         16 efekata + serijsko/paralelno rutiranje
  Arpeggiator/     7 modova, host sync, swing, hold, retrigger
  Sequencer/       16 koraka: vrijednost, vjerovatnoća, ratchet, swing, smooth
  Synth/           Voice (3 endžina) · Synth (32 glasa, stealing, mono/legato/unison, MPE)
  Presets/         JSON format sa verzijom, 500 fabričkih preseta, PresetManager
  SampleManager/   asinhrono učitavanje semplova van audio niti, lock-free objava
  MIDI/            MIDI Learn
  GUI/             LookAndFeel, kontrole vezane za parametre, 6 stranica
Tests/             CoreTests + alati (ComputeTrims, ExportFactory, GuiSnapshot)
installer/         macOS .pkg, Windows Inno Setup, Linux paket
docs/              uputstvo i slike GUI-ja
```

DSP jezgro (`voxera_core`) nema JUCE zavisnost i testira se nezavisno.

## Podaci korisnika

`<app data>/VOXERA/{User Presets, User Samples, Config}` – instalacije i update ih nikad ne diraju.
Fabrički preseti se generišu deterministički u kodu (bit-identično na GCC, Clang i MSVC), pa se ne mogu prepisati.

## Status

Provjereno: DSP jezgro i kompletan plugin (VST3 + Standalone) se kompajliraju bez grešaka sa GCC i Clang;
svi testovi prolaze (i pod ASan/UBSan); 500 preseta proizvode čist zvuk u rasponu −27 do −15 dBFS; GUI je renderovan.

Prije javnog izdanja treba još: prvi CI build na Windows/macOS, `auval`/pluginval rezultati, preslušavanje i
testiranje u DAW-ovima (Logic Pro, Ableton Live, Cubase, FL Studio, Reaper) i Apple Developer ID za potpisane
macOS instalere. Fabrički vokalni semplovi su originalni sintetizovani sadržaj (model glasa); za snimljene
glasove učitajte vlastite fajlove u korisničke slotove.

## Licence

VOXERA kod: vlasnik repozitorija (dodajte LICENSE po izboru). JUCE: AGPLv3 ili komercijalna JUCE licenca –
za distribuciju zatvorenog koda potrebna je komercijalna JUCE licenca. Font Inter: SIL OFL 1.1
(`Resources/Fonts/OFL.txt`).
