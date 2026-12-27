# Nocturne VX-3 - Space Finisher

VST3 (Windows) colour processor for the end of a guitar chain: optical compressor with tube stage, 7-band colour EQ,
16-bit digital reverb with VINTAGE / CLEAN / TAPE modes. JUCE 8, built by GitHub Actions.

* `Source/DSP/Tone.h` - compressor and EQ; `Source/DSP/Nocturne.h` - reverb (31.25 kHz core, windowed-sinc resampling,
  16-bit storage, tap patterns, 8-line feedback delay network).
* `Source/UI` - interface: the background (`Assets/vx_bg.jpg`) is an AI-generated picture (Google Gemini) made from
  the author's own mock-up and prepared by `tools/vx/make_skin.py`; knobs pointers, faders, switches, display and meter
  are drawn in code. `tests/OfflineTest.cpp` - offline checks.

## Licences
* Code: GNU AGPL v3 (`COPYING.txt`), as required by the JUCE framework's open-source licence.
* Font: Barlow Condensed, Copyright 2017 The Barlow Project Authors, SIL Open Font License 1.1 (`Assets/OFL.txt`).
* Factory program names are plain descriptions of the sound (hall, room, plate...); no third-party sounds,
  samples, code or artwork are included.

Original design; not affiliated with or endorsed by any manufacturer.
