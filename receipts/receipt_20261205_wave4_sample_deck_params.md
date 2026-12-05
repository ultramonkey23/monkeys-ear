LAB_RECEIPT_CONTRACT_V1:
RESULT: PASS
PROJECT_ID: monkeys-ear
MISSION: Wave 4 sample deck VST3 parameter surface + preset recall — wire SampleDeck behavior and chop maps through PresetData and the ME02 VST3 state envelope (params 259..266 + SD_MAP side channel), prove recall with fresh-object probes, run cross-node validation.
FILES_CHANGED: CMakeLists.txt, include/monkeys_ear/engine.h, include/monkeys_ear/preset.h, include/monkeys_ear/sample_deck.h, src/engine.cpp, src/preset.cpp, test/test_dsp_core.cpp, test/test_sample_deck.cpp, test/test_vst3_host_probe.cpp, vst3/editor_bridge.h, vst3/preset_param_snapshot.h, vst3/vst3_entry.cpp, receipts/receipt_20261205_wave4_sample_deck_params.md
START_HEAD: 10cf79e299f49bfed7d7b82212e644842b4acce0
END_HEAD: 70eed468cabb25df95ae838de5c34389da842ef8
COMMIT: 70eed468cabb25df95ae838de5c34389da842ef8
VALIDATION_RESULT: PASS
RECOMMENDED_NEXT_ACTION: Run run_tests.bat + the three Windows VST3 host probes on the desktop node (the v11 envelope migration cases are written but unexecuted there), then the REAPER save/reopen and Android NDK host measurement gates that remain open.

## DIRECTOR_READABLE

The sample deck now has a complete recall surface. Deck behavior rides
appended preset keys (SD_ENABLED/SD_SLOT/SD_BASE_NOTE/SD_LEVEL/SD_ATTACK/
SD_RELEASE/SD_ONE_SHOT/SD_LOOP, params 259..266 in the VST3 stream) and the
8x32 chop maps ride SD_MAP_<slot> lines in .mepreset text plus a dedicated
side channel in the ME02 state envelope (state version 11, same bounded
has-flag + length + payload shape as the frozen growth_snapshot channel —
maps cannot fit the float parameter stream).

Recall contract honored on both axes. .mepreset: fresh PresetData round-trips
every deck value and map pair; legacy patches without SD_ keys neutralize a
reused instance exactly; malformed scalars fall back to neutral and clamp
instead of throwing through a host callback; a malformed map pair rejects
that slot's WHOLE map — never a partial silent slice set. VST3: versioned
envelope (ME02 v11), short/corrupt streams stage nothing before publish,
pre-v11 streams recall and neutralize maps, out-of-range params clamp, and
the restore replays as one whole snapshot through the existing
restored_snapshot_pending path. Chop maps reach the DSP through a fixed-buffer
allocation-free parse (RT-legal at restore replay time).

Behavioral truths proven by probes: recalled deck settings carry into DSP
(recalled map + level produce a sounding voice and non-silent output; a
recalled disabled deck opens no voices); explicit chop maps survive content
loads while capture commits reset to the whole-slot map; maps can be set
before content (bounds checked against slot capacity at set time, against
committed content at trigger time — triggers into dead ranges refuse without
voices). Engine single-source-of-truth repair: set_sample_deck_settings now
persists through PresetData + apply_macros, so later macro applications can
no longer silently revert live deck settings.

## AI_DRIFT_LOCK

Local proof on the Termux host (cmake/ninja, clang C++20): the full mandatory
battery — monkeys_ear_test_runner, onion_projection, preset_growth, tube_rack,
tone_algorithms, reverb_rt, snapshot_replay, pattern_transport, stem_bundle,
sample_deck, vocal_target_chain, vocal_tracker, upgrade, and
`monkeys_ear_stem_render --selftest` — 14/14 exit 0 on `70eed468...`, verified
pushed and equal to origin/master. research/listening python suite 12/12.
Recall-specific probes executed: fresh-object preset round trip, legacy
neutral reset, scalar clamp/fallback, chop-map transactional rejection,
deck-map side-channel codec round trip, factory projection coverage of
params 259..266 with reverse round trip, engine preset recall with DSP
consequence.

UNEXECUTED and honestly bounded: the Windows VST3 host probes
(monkeys_ear_host_probe / vocal_host / onion_eq_host, run_tests.bat) were NOT
run this wave — the v11 envelope size migrations and the fresh
component/controller deck-map round-trip case were added to
test_vst3_host_probe.cpp but are compiled/run only under `if(WIN32)`. The
desktop node dispatch reached its allowlisted surface only:
nucbox-validate PASS (34 lab tests on the nucbox worker), desktop-device-all
ran its ADB device probe and reported "no adb device in 'device' state"
(device-reality truth for that node right now, unrelated to monkeys-ear).
Direct ssh to the nodes is key-rejected and remote-reach exposes no generic
command lane, so run_tests.bat on the desktop remains a manual/open gate.
Human musical listening, live physical MIDI/mic playtesting, REAPER GUI
save/reopen, Android device audio, and editor-UI chop-map editing (the bridge
transport exists; the native editor screen does not) remain UNVERIFIED and
OPEN.

## TECHNICAL_RECEIPT

Two commits: `dc7c531` (param surface + preset recall + engine truth repair)
and `70eed46` (SD_MAP side channel: PresetData::serialize_deck_maps/
apply_deck_maps, SharedPluginState double-buffered staging consumed by
process(), write/read_plugin_state v11 channel, editor-bridge get/set
extensions with matching probe vtable order, set_slices(slot,nullptr,0)
whole-slot reset, host-probe size migrations 12+267*4+10). Param conventions
follow the established append-only pattern: kNumParams 267, stepCount
discretes (Enable/One-Shot/Loop=1, Trigger Slot=8, Base Note=128), titles
"SAMPLE: ..." in extTitles4, sqrt time maps for Attack (0..100 ms) and
Release (0..500 ms), defaults matching PresetData neutral (deck disabled,
slot 0, C4, level 1.0, 2 ms/8 ms, one-shot on, loop off). Backward recall:
count<kNumParams fills new params from defaults; pre-v11 streams keep their
growth channel and neutralize maps; legacy .mepreset keys reset deck fields
before parse.
