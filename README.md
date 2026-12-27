# Nocturne VX-3 - Space Finisher

VST3 (Windows) colour processor for the end of a guitar chain: optical compressor with tube stage, 7-band colour EQ,
16-bit digital reverb with VINTAGE / CLEAN / DIRTY modes. JUCE 8, built by GitHub Actions.

* `Source/DSP/Tone.h` - compressor and EQ; `Source/DSP/Nocturne.h` - reverb (31.25 kHz core, windowed-sinc resampling,
  16-bit storage, tap patterns, 8-line feedback delay network).
* `Source/UI` - interface (top from `tools/vx/make_skin.py`, panel drawn in code). `tests/OfflineTest.cpp` - offline checks.

Original design; not affiliated with or endorsed by any manufacturer.
