LAB_RECEIPT_CONTRACT_V1:
RESULT: PASS
PROJECT_ID: monkeys-ear
MISSION: Wave 3 sample loading / capture playback deck — the mobile DAW follow-through pressure (capture -> chop -> play -> resample) on the shared C++ core, executed through Ultramonkeydog Lab on the Termux host.
FILES_CHANGED: CMakeLists.txt, run_tests.bat, docs/ARCHITECTURE.md, docs/MOBILE_DAW_ENGINEERING.md, include/monkeys_ear/engine.h, include/monkeys_ear/sample_deck.h, src/engine.cpp, test/test_sample_deck.cpp, receipts/receipt_20261205_wave3_sample_deck.md
START_HEAD: c83112822657f55c3d60dc37ec1bc85db1d4596a
END_HEAD: 9d8158bc555d368359628d5381e2a8672c284dcf
COMMIT: 9d8158bc555d368359628d5381e2a8672c284dcf
VALIDATION_RESULT: PASS
RECOMMENDED_NEXT_ACTION: Wire the sample deck's slot/slice surface through PresetData and the VST3 param snapshot, then run the physical REAPER playtest and Android NDK host measurement that remain open.

## DIRECTOR_READABLE

`include/monkeys_ear/sample_deck.h` adds a zero-allocation sample loading /
capture playback deck: 8 fixed-capacity mono slots (262144 frames preallocated
at construction), a 32-slice chop map per slot, a fixed 16-voice RT pool with
linear interpolation, MIDI-note pitch vs slot root note with source-rate
resampling, one-shot or sustained note-off behaviour, optional slice looping,
and click-free attack/release envelopes. Notes map to slices MPC-style with a
whole-slot transposed fallback, so one capture can be chopped *or* played as a
pitched instrument. Live capture (`capture_arm`/`capture_stop`/`capture_abort`)
records the raw external input on the audio thread and commits transactionally
at stop; an empty capture never destroys committed content, triggers are
refused into a capturing slot, and managed-thread mutation (`load_frames`,
`load_wav_file`, `set_slices`, `set_settings`) is rejected transactionally
while the target slot sounds or captures. Offline WAV intake covers PCM
16/24/32 and IEEE float32, mono or stereo-downmixed.

Engine integration: enabled decks sum into the resolved exciter in any route
mode; MIDI note-on triggers mapped slices layered with the synth (own note-id
namespace >= 20000), note-off/all-notes-off forward to the deck, and `reset()`
aborts captures. Disabled decks are bitwise-invisible in the render path, so
existing presets and snapshot tests are unchanged.

Second real repair found during the wave: under clang/gcc `-ffast-math`, test
injections of inf/NaN fold to finite garbage and the inline bit-level guards
are assumed always-true — every non-finite rejection assertion was silently
void on this toolchain (4 pre-existing probes failed on the Termux host for
exactly this reason; memory-carried non-finites survive, scalar-constant ones
do not). Test targets now build with `-fno-fast-math` (product core keeps its
fast-math flags), restoring the hostile-value battery to real strength.

## AI_DRIFT_LOCK

All sample deck claims (slot commits, transactional rejection, slicing, pitch
ratios, interpolation, one-shot/loop lifecycles, capture commit/abort, 24-bit
WAV round-trip, engine integration, zero global `operator new` calls across
20,000 process frames with 16 voices + active capture) rest on deterministic
C++ probes executed on the Termux host (cmake/ninja, clang C++20): 13/13
mandatory probes plus `monkeys_ear_stem_render --selftest` PASS.
`run_tests.bat` itself is Windows-only and was NOT run; the three Windows
VST3 host probes remain unexecuted here. Human musical listening, live
physical MIDI/mic playtesting, REAPER GUI sessions, Android device audio, and
the VST3 parameter surface for slots/slices (not yet wired through PresetData)
remain UNVERIFIED and OPEN.

## TECHNICAL_RECEIPT

Wave 3 implementation is `include/monkeys_ear/sample_deck.h` +
`MonkeysEarEngine::sample_deck()` forwarding in `src/engine.cpp`; probe
`test/test_sample_deck.cpp` registered as `monkeys_ear_sample_deck_probe`
(CMake + `run_tests.bat` mandatory list, `MONKEYS_EAR_SAMPLE_INTEGRATION=1`).
Full battery after the two repairs: monkeys_ear_test_runner, onion_projection,
preset_growth, tube_rack, tone_algorithms, reverb_rt, snapshot_replay,
pattern_transport, stem_bundle, sample_deck, vocal_target_chain,
vocal_tracker, upgrade, and `monkeys_ear_stem_render --selftest` — all exit 0
on `9d8158bc555d368359628d5381e2a8672c284dcf`, which is verified pushed and
equal to `origin/master`.
