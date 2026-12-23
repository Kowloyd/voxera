# Changelog

## 1.0.0 – 2026-12-23

Prvo izdanje.

- Tri endžina: analogni sintisajzer, vokalni multisampler (Classic / Granular / Formant Lock), formantna sinteza.
- 10 tipova filtera po endžinu + master filter; 4 LFO-a, 3 mod envelope, matrica sa 16 slotova.
- 16 efekata sa serijskim/paralelnim rutiranjem; stutter/buffer shaper sa 8 ritmičkih patterna.
- Arpeggiator (7 modova) i 16-koračni sekvencer sa vjerovatnoćom, ratchetom i 4 memorije patterna.
- 32 glasa, Poly/Mono/Legato/Unison, glide, MPE, MIDI Learn, Program Change, MIDI Clock.
- 500 fabričkih preseta (identični na svim kompajlerima, ujednačene glasnoće), 20 originalnih vokalnih setova,
  učitavanje WAV/AIFF/FLAC, JSON format preseta sa verzijom.
- GUI sa 6 stranica, zoom 50–150 %, high-DPI.
- Instaleri: macOS .pkg (Universal, opcionalno potpisivanje i notarizacija), Windows Inno Setup, Linux tar.gz.
- CI: build + testovi + pluginval/auval na sva tri sistema; release workflow za tagove `v*`.
