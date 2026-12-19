cmake_minimum_required(VERSION 3.20)
project(monkeys_ear VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/O2 /fp:fast /W4)
else()
    add_compile_options(-O3 -ffast-math -Wall -Wextra -Wno-unused-parameter)
endif()

# Hostile-value tests must inject real inf/NaN bit patterns. Under clang/gcc
# -ffast-math those constants fold to finite garbage and the inline bit-level
# guards are assumed always-true, silently voiding every non-finite rejection
# test. Test targets drop -ffast-math for this reason; the product core keeps
# its fast-math flags unchanged.
function(monkeys_ear_test_target target)
    if(NOT MSVC)
        target_compile_options(${target} PRIVATE -fno-fast-math)
    endif()
endfunction()

add_library(monkeys_ear_core STATIC
    src/voice.cpp
    src/wavetable.cpp
    src/onion_skin_eq.cpp
    src/onion_eq_module.cpp
    src/ecosystem_bus.cpp
    src/filter.cpp
    src/drive_tube.cpp
    src/tube_rack.cpp
    src/resonator_cab.cpp
    src/delay.cpp
    src/fdn_reverb.cpp
    src/audio_input.cpp
    src/vocal_target.cpp
    src/vocal_module.cpp
    src/safety_limiter.cpp
    src/latency_meter.cpp
    src/preset.cpp
    src/chrono_state.cpp
    src/lfo.cpp
    src/tonal.cpp
    src/sound_space.cpp
    src/engine.cpp
)
# Core is linked into multiple VST3 shared-library wrappers.
set_target_properties(monkeys_ear_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(monkeys_ear_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# Native-engine verification for offline developmental preset growth.
add_executable(monkeys_ear_preset_growth_probe test/test_preset_growth.cpp)
monkeys_ear_test_target(monkeys_ear_preset_growth_probe)
target_link_libraries(monkeys_ear_preset_growth_probe PRIVATE monkeys_ear_core)

add_executable(monkeys_ear_test_runner test/test_dsp_core.cpp)
monkeys_ear_test_target(monkeys_ear_test_runner)
target_include_directories(monkeys_ear_test_runner PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/test)
target_link_libraries(monkeys_ear_test_runner PRIVATE monkeys_ear_core)

# Bounded projection decisions used by both instrument and standalone Onion EQ.
add_executable(monkeys_ear_onion_projection_probe test/test_onion_projection.cpp)
monkeys_ear_test_target(monkeys_ear_onion_projection_probe)
target_link_libraries(monkeys_ear_onion_projection_probe PRIVATE monkeys_ear_core)

# Product pattern/loop quantization program: compile-time note identity and
# sample-frame scheduling feed the SAME real synth/FX engine via MIDI calls.
# The cross-platform mock checks exact timing, while this target also renders
# audio through MonkeysEarEngine (no separate demonstration synthesizer).
add_executable(monkeys_ear_pattern_transport_probe test/test_pattern_transport.cpp)
monkeys_ear_test_target(monkeys_ear_pattern_transport_probe)
target_link_libraries(monkeys_ear_pattern_transport_probe PRIVATE monkeys_ear_core)
target_compile_definitions(monkeys_ear_pattern_transport_probe PRIVATE
    MONKEYS_EAR_PATTERN_INTEGRATION=1)

# Actual PCM stem export: the standalone tests read WAV bytes and metadata,
# and the integrated target renders two different existing Monkey's Ear sounds
# through the same PatternPlayer -> MonkeysEarEngine path before stem export.
add_executable(monkeys_ear_stem_bundle_probe test/test_stem_bundle.cpp)
monkeys_ear_test_target(monkeys_ear_stem_bundle_probe)
target_link_libraries(monkeys_ear_stem_bundle_probe PRIVATE monkeys_ear_core)
target_compile_definitions(monkeys_ear_stem_bundle_probe PRIVATE
    MONKEYS_EAR_STEM_INTEGRATION=1)

add_executable(monkeys_ear_stem_render src/stem_render_cli.cpp)
target_link_libraries(monkeys_ear_stem_render PRIVATE monkeys_ear_core)

# Wave 3: sample loading / capture playback deck. Standalone deterministic
# probes (slot commits, slicing, capture lifecycle, WAV round-trip, zero-alloc
# proof) plus the integrated engine path (deck summed into MonkeysEarEngine).
add_executable(monkeys_ear_sample_deck_probe test/test_sample_deck.cpp)
monkeys_ear_test_target(monkeys_ear_sample_deck_probe)
target_link_libraries(monkeys_ear_sample_deck_probe PRIVATE monkeys_ear_core)
target_include_directories(monkeys_ear_sample_deck_probe PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(monkeys_ear_sample_deck_probe PRIVATE
    MONKEYS_EAR_SAMPLE_INTEGRATION=1)

# The four-tube rack is product DSP. Run its focused tests in addition to
# the whole-engine suite, not as a disconnected prototype executable.
add_executable(monkeys_ear_tube_rack_probe test/test_tube_rack.cpp)
monkeys_ear_test_target(monkeys_ear_tube_rack_probe)
target_link_libraries(monkeys_ear_tube_rack_probe PRIVATE monkeys_ear_core)

# Hard musical-tone invariants for the actual filter, legacy triode and
# shared saturation curve: brightness response, even/odd dirt, DC-free idle,
# cutoff movement and warmth bandwidth. Part of the canonical DSP core.
add_executable(monkeys_ear_tone_algorithms_probe test/test_tone_algorithms.cpp)
monkeys_ear_test_target(monkeys_ear_tone_algorithms_probe)
target_link_libraries(monkeys_ear_tone_algorithms_probe PRIVATE monkeys_ear_core)

# Exercise the *production* FDN in a no-heap, no-reset, continuous-room-morph
# proof. Deliberately separate test process to count global operator new calls.
add_executable(monkeys_ear_reverb_rt_probe test/test_reverb_rt.cpp)
monkeys_ear_test_target(monkeys_ear_reverb_rt_probe)
target_link_libraries(monkeys_ear_reverb_rt_probe PRIVATE monkeys_ear_core)

# This test exercises the exact snapshot ordering helper used by the VST3
# processor on project recall. Run it without the Windows host as well.
add_executable(monkeys_ear_snapshot_replay_probe test/test_snapshot_replay.cpp)
monkeys_ear_test_target(monkeys_ear_snapshot_replay_probe)
target_include_directories(monkeys_ear_snapshot_replay_probe PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Small isolated characterization harness for the pitch evidence layer. Keep it
# separate from the large DSP suite so adversarial tracker work stays bounded.
add_executable(monkeys_ear_vocal_tracker_probe test/test_vocal_tracker_probe.cpp)
monkeys_ear_test_target(monkeys_ear_vocal_tracker_probe)
target_link_libraries(monkeys_ear_vocal_tracker_probe PRIVATE monkeys_ear_core)

# Research characterization probe for the product pitch chain
# (VocalTargetEngine -> process_vocal_sample) driven with synthetic
# time-varying contours; synthetic evidence never claims listening quality.
add_executable(monkeys_ear_vocal_target_chain_probe test/test_vocal_target_chain_probe.cpp)
monkeys_ear_test_target(monkeys_ear_vocal_target_chain_probe)
target_link_libraries(monkeys_ear_vocal_target_chain_probe PRIVATE monkeys_ear_core)

add_executable(monkeys_ear_upgrade_probe test/test_upgrade_probe.cpp)
monkeys_ear_test_target(monkeys_ear_upgrade_probe)
target_link_libraries(monkeys_ear_upgrade_probe PRIVATE monkeys_ear_core)

# ME02 state-envelope recall proof on any host: drives the real
# write_plugin_state/read_plugin_state codec from vst3_entry.cpp directly
# (migration, corruption, side channels), so envelope claims execute
# locally instead of only in the Windows host probes.
add_executable(monkeys_ear_vst3_state_envelope_probe
    test/test_vst3_state_envelope.cpp vst3/native_editor.cpp)
monkeys_ear_test_target(monkeys_ear_vst3_state_envelope_probe)
target_include_directories(monkeys_ear_vst3_state_envelope_probe PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/vst3)
target_link_libraries(monkeys_ear_vst3_state_envelope_probe PRIVATE monkeys_ear_core)

# Legacy combined VST3 remains during migration. Standalone wrappers sit beside
# it and link the same core; no DSP fork is permitted.
add_library(monkeys_ear SHARED vst3/vst3_entry.cpp vst3/native_editor.cpp)
target_include_directories(monkeys_ear PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/vst3)
target_link_libraries(monkeys_ear PRIVATE monkeys_ear_core)
if(WIN32)
    target_compile_definitions(monkeys_ear PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(monkeys_ear PRIVATE user32 gdi32 gdiplus ole32)
endif()
set_target_properties(monkeys_ear PROPERTIES OUTPUT_NAME "monkeys_ear" SUFFIX ".vst3" PREFIX "")

# Standalone-useful ecosystem module: intentionally a separate binary, not a
# hidden mode in the full instrument/FX bundle.
add_library(monkeys_ear_vocal SHARED vst3/vocal_vst3_entry.cpp)
target_include_directories(monkeys_ear_vocal PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/vst3)
target_link_libraries(monkeys_ear_vocal PRIVATE monkeys_ear_core)
if(WIN32)
    target_link_libraries(monkeys_ear_vocal PRIVATE user32 gdi32)
endif()
set_target_properties(monkeys_ear_vocal PROPERTIES OUTPUT_NAME "monkeys_ear_vocal" SUFFIX ".vst3" PREFIX "")
# vocal_vst3_entry.cpp uses the Windows DLL entrypoint types. Force the platform
# declarations for MSVC without coupling the cross-platform DSP core to Win32.
# NOMINMAX keeps windows.h from replacing std::min/std::max in DSP headers.
if(MSVC)
    target_compile_definitions(monkeys_ear_vocal PRIVATE NOMINMAX)
    target_compile_options(monkeys_ear_vocal PRIVATE /FIwindows.h)
elseif(WIN32)
    target_compile_definitions(monkeys_ear_vocal PRIVATE NOMINMAX)
    target_compile_options(monkeys_ear_vocal PRIVATE -include windows.h)
endif()

# Standalone 24-band ERB Onion Skin Dynamic + Surgical EQ VST3 FX:
# usable on any track with Main + optional Sidechain 3/4 + MEC3 Ecosystem link.
add_library(monkeys_ear_onion_eq SHARED vst3/onion_eq_vst3_entry.cpp)
target_include_directories(monkeys_ear_onion_eq PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/vst3)
target_link_libraries(monkeys_ear_onion_eq PRIVATE monkeys_ear_core)
if(WIN32)
    target_compile_definitions(monkeys_ear_onion_eq PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(monkeys_ear_onion_eq PRIVATE user32 gdi32 gdiplus ole32)
endif()
set_target_properties(monkeys_ear_onion_eq PROPERTIES OUTPUT_NAME "monkeys_ear_onion_eq" SUFFIX ".vst3" PREFIX "")

if(WIN32)
    add_executable(monkeys_ear_host_probe test/test_vst3_host_probe.cpp)
    # Probe aliases the real editor bridge + preset projection headers,
    # which include monkeys_ear/* owners from include/.
    target_include_directories(monkeys_ear_host_probe PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/vst3 ${CMAKE_CURRENT_SOURCE_DIR}/include)
    add_executable(monkeys_ear_vocal_host_probe test/test_vocal_vst3_probe.cpp)
    target_include_directories(monkeys_ear_vocal_host_probe PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/vst3
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    add_executable(monkeys_ear_onion_eq_host_probe test/test_onion_eq_vst3_probe.cpp)
    target_include_directories(monkeys_ear_onion_eq_host_probe PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/vst3
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(monkeys_ear_onion_eq_host_probe PRIVATE monkeys_ear_core)
endif()
