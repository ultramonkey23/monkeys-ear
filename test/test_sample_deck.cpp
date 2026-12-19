#ifdef NDEBUG
#undef NDEBUG
#endif
#include "monkeys_ear/sample_deck.h"
#include "monkeys_ear/wav_writer.h"
#include "vst3/preset_param_snapshot.h"
#ifdef MONKEYS_EAR_SAMPLE_INTEGRATION
#include "monkeys_ear/engine.h"
#endif

#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <limits>
#include <new>
#include <vector>

namespace {

std::size_t g_total_allocations = 0;

struct AllocationCountScope {
    std::size_t baseline = 0;
    AllocationCountScope() : baseline(g_total_allocations) {}
    std::size_t delta() const { return g_total_allocations - baseline; }
};

std::vector<float> ramp(std::size_t count, float start, float step) {
    std::vector<float> v(count);
    for (std::size_t i = 0; i < count; ++i) v[i] = start + step * static_cast<float>(i);
    return v;
}

void test_load_frames_and_trigger() {
    monkeys_ear::SampleDeck deck;
    deck.prepare(48000.0);
    const std::vector<float> frames = ramp(1024, 0.0f, 1.0f / 1024.0f);
    assert(deck.load_frames(0, frames.data(), frames.size(), 48000.0, 60));
    assert(deck.slot(0).valid);
    assert(deck.slot(0).frame_count == 1024);
    assert(deck.slot(0).slice_count == 1);

    monkeys_ear::SampleDeckSettings settings;
    settings.enabled = true;
    settings.one_shot = true;
    settings.attack_seconds = 0.0f;
    settings.release_seconds = 0.0f;
    deck.set_settings(settings);

    assert(deck.trigger_note(60, 1.0f, 42));
    assert(deck.active_voices() == 1);
    const float out = deck.process_sample(0.0f);
    assert(std::isfinite(out));
    assert(std::abs(out - 0.0f) < 1e-4f); // first frame of the ramp
    // Advance to frame 512 (rate 1.0); mid-slice value must match the data.
    for (int i = 0; i < 511; ++i) deck.process_sample(0.0f);
    const float mid = deck.process_sample(0.0f);
    assert(std::abs(mid - frames[512]) < 1e-4f);
    // One-shot completes and frees its voice.
    for (int i = 0; i < 2048; ++i) deck.process_sample(0.0f);
    assert(deck.active_voices() == 0);
}

void test_pitch_ratio() {
    monkeys_ear::SampleDeck deck;
    deck.prepare(48000.0);
    const std::vector<float> frames = ramp(4096, 0.0f, 1.0f / 4096.0f);
    assert(deck.load_frames(0, frames.data(), frames.size(), 48000.0, 60));
    monkeys_ear::SampleDeckSettings settings;
    settings.enabled = true;
    settings.attack_seconds = 0.0f;
    settings.one_shot = true;
    deck.set_settings(settings);

    // +12 semitones must double the read rate.
    assert(deck.trigger_note(72, 1.0f, 7));
    deck.process_sample(0.0f); // phase 0 -> 2
    const float at_two = deck.process_sample(0.0f);
    assert(std::abs(at_two - frames[2]) < 1e-4f);
}

void test_interpolation() {
    monkeys_ear::SampleDeck deck;
    deck.prepare(48000.0);
    std::vector<float> frames(4, 0.0f);
    frames[0] = 0.0f;
    frames[1] = 1.0f;
    frames[2] = 0.0f;
    frames[3] = 0.0f;
    assert(deck.load_frames(0, frames.data(), frames.size(), 24000.0, 60));
    monkeys_ear::SampleDeckSettings settings;
    settings.enabled = true;
    settings.attack_seconds = 0.0f;
    settings.one_shot = true;
    deck.set_settings(settings);
    // rate = 24000/48000 = 0.5 -> samples at phase 0.0, 0.5, 1.0.
    assert(deck.trigger_note(60, 1.0f, 1));
    const float s0 = deck.process_sample(0.0f);
    const float s1 = deck.process_sample(0.0f);
    const float s2 = deck.process_sample(0.0f);
    assert(std::abs(s0 - 0.0f) < 1e-6f);
    assert(std::abs(s1 - 0.5f) < 1e-6f); // halfway between frame 0 and 1
    assert(std::abs(s2 - 1.0f) < 1e-6f);
}

void test_sustained_release_and_loop() {
    monkeys_ear::SampleDeck deck;
    deck.prepare(48000.0);
    std::vector<float> frames(8, 1.0f);
    assert(deck.load_frames(0, frames.data(), frames.size(), 48000.0, 60));
    monkeys_ear::SampleDeckSettings settings;
    settings.enabled = true;
    settings.attack_seconds = 0.0f;
    settings.release_seconds = 0.0f;
    settings.one_shot = false;
    settings.loop_slices = true;
    deck.set_settings(settings);

    assert(deck.trigger_note(60, 1.0f, 3));
    for (int i = 0; i < 64; ++i) {
        const float out = deck.process_sample(0.0f);
        assert(std::abs(out - 1.0f) < 1e-4f); // loops forever while held
        assert(deck.active_voices() == 1);
    }
    deck.release_note(60);
    deck.process_sample(0.0f);
    assert(deck.active_voices() == 0); // release_seconds = 0 snaps

    // Non-looping held voice ends at the slice end even without note-off.
    settings.loop_slices = false;
    deck.set_settings(settings);
    assert(deck.trigger_note(60, 1.0f, 4));
    for (int i = 0; i < 32; ++i) deck.process_sample(0.0f);
    assert(deck.active_voices() == 0);
}

void test_slices() {
    monkeys_ear::SampleDeck deck;
    deck.prepare(48000.0);
    const std::vector<float> frames = ramp(4096, 0.0f, 1.0f / 4096.0f);
    assert(deck.load_frames(0, frames.data(), frames.size(), 48000.0, 60));
    monkeys_ear::SampleSlice slices[2];
    slices[0].start_frame = 0;
    slices[0].end_frame = 1024;
    slices[1].start_frame = 1024;
    slices[1].end_frame = 2048;
    assert(deck.set_slices(0, slices, 2));
    assert(deck.slot(0).slice_count == 2);

    monkeys_ear::SampleDeckSettings settings;
    settings.enabled = true;
    settings.attack_seconds = 0.0f;
    settings.one_shot = true;
    deck.set_settings(settings);
    // base_note 60 -> slice 0; note 61 -> slice 1.
    assert(deck.trigger_note(61, 1.0f, 5));
    const float out = deck.process_sample(0.0f);
    assert(std::abs(out - frames[1024]) < 1e-4f);

    // Invalid slice maps are rejected transactionally at set time against the
    // slot capacity; content overflow is refused at trigger time instead.
    monkeys_ear::SampleSlice bad[1];
    bad[0].start_frame = 100;
    bad[0].end_frame = 50;
    assert(!deck.set_slices(0, bad, 1));
    bad[0].start_frame = 0;
    bad[0].end_frame = monkeys_ear::kSampleSlotMaxFrames + 1;
    assert(!deck.set_slices(0, bad, 1));
    assert(deck.slot(0).slice_count == 2); // unchanged

    // A map past the current content still commits (maps may precede content),
    // but triggers into the dead range are refused without new voices.
    bad[0].start_frame = 0;
    bad[0].end_frame = 99999;
    assert(deck.set_slices(0, bad, 1));
    assert(deck.slot(0).slice_count == 1);
    const auto voices_before = deck.active_voices();
    assert(!deck.trigger_note(60, 1.0f, 6));
    assert(deck.active_voices() == voices_before);
}

void test_transactional_rejection() {
    monkeys_ear::SampleDeck deck;
    deck.prepare(48000.0);
    std::vector<float> frames(256, 0.5f);
    assert(deck.load_frames(0, frames.data(), frames.size(), 48000.0, 60));

    std::vector<float> bad(256, 0.0f);
    bad[100] = std::numeric_limits<float>::quiet_NaN();
    assert(!deck.load_frames(0, bad.data(), bad.size(), 48000.0, 60));
    assert(deck.slot(0).frame_count == 256); // previous commit preserved
    assert(!deck.load_frames(0, frames.data(), frames.size(), 4000.0, 60));  // rate out of range
    assert(!deck.load_frames(0, frames.data(), 0, 48000.0, 60));             // empty
    assert(!deck.load_frames(-1, frames.data(), frames.size(), 48000.0, 60));
    assert(!deck.load_frames(monkeys_ear::kSampleDeckSlots, frames.data(),
                             frames.size(), 48000.0, 60));

    // Busy-slot rejection: a sounding voice locks managed-thread mutation.
    monkeys_ear::SampleDeckSettings settings;
    settings.enabled = true;
    settings.attack_seconds = 0.0f;
    settings.one_shot = true;
    deck.set_settings(settings);
    assert(deck.trigger_note(60, 1.0f, 9));
    assert(deck.slot_busy(0));
    assert(!deck.load_frames(0, frames.data(), frames.size(), 48000.0, 60));
    assert(deck.slot(0).frame_count == 256);
}

void test_capture_commit() {
    monkeys_ear::SampleDeck deck;
    deck.prepare(48000.0);
    const std::vector<float> existing(64, 0.25f);
    assert(deck.load_frames(1, existing.data(), existing.size(), 48000.0, 60));

    // Capture 8 frames into slot 0 and commit.
    assert(deck.capture_arm(0));
    assert(!deck.capture_arm(0)); // no double arm
    assert(!deck.capture_arm(1)); // single capture at a time
    assert(deck.capturing());
    for (int i = 0; i < 8; ++i) {
        deck.process_sample(0.1f * static_cast<float>(i + 1));
    }
    assert(deck.captured_frames() == 8);
    deck.capture_stop();
    assert(!deck.capturing());
    assert(deck.slot(0).valid);
    assert(deck.slot(0).frame_count == 8);
    assert(std::abs(deck.slot(0).frames[3] - 0.4f) < 1e-6f);

    // Triggers are refused into a capturing slot; a committed capture with
    // content replaces the slot; an empty capture preserves it.
    assert(deck.capture_arm(1));
    monkeys_ear::SampleDeckSettings settings;
    settings.enabled = true;
    deck.set_settings(settings);
    assert(!deck.trigger_slice(1, 0, 1.0f, 1, true));
    deck.process_sample(0.5f);
    deck.capture_stop();
    assert(deck.slot(1).frame_count == 1); // 1-frame capture commits
    assert(deck.capture_arm(1));
    deck.capture_stop();
    assert(deck.slot(1).frame_count == 1); // empty capture preserves content
}

void test_capture_abort_discards() {
    monkeys_ear::SampleDeck deck;
    deck.prepare(48000.0);
    assert(deck.capture_arm(2));
    deck.process_sample(0.9f);
    deck.process_sample(0.8f);
    deck.capture_abort();
    assert(!deck.slot(2).valid); // nothing committed
    // Empty stop preserves previous content.
    const std::vector<float> existing(32, 0.5f);
    assert(deck.load_frames(2, existing.data(), existing.size(), 48000.0, 60));
    assert(deck.capture_arm(2));
    deck.capture_stop();
    assert(deck.slot(2).valid);
    assert(deck.slot(2).frame_count == 32);
}

void test_wav_round_trip() {
    const std::string path = (std::filesystem::temp_directory_path() /
                              "monkeys_ear_sample_deck_rt.wav").string();
    const std::vector<float> left = ramp(600, -0.5f, 1.0f / 600.0f);
    const std::vector<float> right = left; // stereo identical -> downmix = mono
    assert(monkeys_ear::WavWriter::write_wav_24bit(path, left, right, 44100));

    monkeys_ear::SampleDeck deck;
    deck.prepare(48000.0);
    assert(deck.load_wav_file(3, path));
    assert(deck.slot(3).valid);
    assert(deck.slot(3).frame_count == 600);
    assert(std::abs(deck.slot(3).source_rate - 44100.0) < 1e-9);
    for (std::size_t i = 0; i < 600; ++i) {
        assert(std::abs(deck.slot(3).frames[i] - left[i]) < 1e-5f);
    }
    assert(!deck.load_wav_file(3, "/nonexistent/path.wav"));
    std::remove(path.c_str());
}

void test_zero_allocation_process() {
    monkeys_ear::SampleDeck deck;
    deck.prepare(48000.0);
    const std::vector<float> frames = ramp(4096, 0.0f, 1.0f / 4096.0f);
    assert(deck.load_frames(0, frames.data(), frames.size(), 48000.0, 60));
    monkeys_ear::SampleDeckSettings settings;
    settings.enabled = true;
    settings.attack_seconds = 0.005f;
    settings.release_seconds = 0.005f;
    settings.one_shot = false;
    settings.loop_slices = true;
    deck.set_settings(settings);
    for (int v = 0; v < monkeys_ear::kSampleDeckVoices; ++v) {
        assert(deck.trigger_note(60 + v % 8, 1.0f, v));
    }
    assert(deck.capture_arm(1));

    AllocationCountScope scope;
    for (int i = 0; i < 20000; ++i) {
        const float out = deck.process_sample(0.1f);
        assert(std::isfinite(out));
    }
    assert(scope.delta() == 0);
    deck.capture_stop();
}

#ifdef MONKEYS_EAR_SAMPLE_INTEGRATION
void test_engine_integration() {
    monkeys_ear::MonkeysEarEngine engine;
    engine.init(48000.0f, 256);
    monkeys_ear::SampleDeckSettings settings;
    settings.enabled = true;
    settings.attack_seconds = 0.0f;
    settings.release_seconds = 0.0f;
    settings.one_shot = true;
    engine.set_sample_deck_settings(settings);
    std::vector<float> frames(512, 0.5f);
    assert(engine.sample_deck().load_frames(0, frames.data(), frames.size(), 48000.0, 60));

    engine.handle_midi_note_on(60, 1.0f, 0, 1);
    assert(engine.sample_deck().active_voices() == 1);
    std::vector<float> out_l(256, 0.0f);
    std::vector<float> out_r(256, 0.0f);
    engine.process_block(nullptr, nullptr, out_l.data(), out_r.data(), 256);
    for (std::size_t i = 0; i < 256; ++i) {
        assert(std::isfinite(out_l[i]));
        assert(std::isfinite(out_r[i]));
    }
    engine.handle_all_notes_off();
    engine.process_block(nullptr, nullptr, out_l.data(), out_r.data(), 256);

    // Disabled deck must not create voices from MIDI.
    settings.enabled = false;
    engine.set_sample_deck_settings(settings);
    engine.handle_midi_note_on(64, 1.0f, 0, 2);
    assert(engine.sample_deck().active_voices() == 0);
}

void test_engine_preset_recall() {
    using namespace monkeys_ear;
    MonkeysEarEngine engine;
    engine.init(48000.0f, 256);

    PresetData p;
    p.sample_deck_enabled = true;
    p.sample_deck_trigger_slot = 2;
    p.sample_deck_base_note = 60;
    p.sample_deck_level = 1.5f;
    p.sample_deck_attack = 0.0f;
    p.sample_deck_release = 0.005f;
    p.sample_deck_one_shot = true;
    p.sample_deck_loop = false;
    p.sample_deck_slice_counts[2] = 1;
    p.sample_deck_slices[2][0] = {0, 512};
    engine.load_preset(p);

    auto& deck = engine.sample_deck();
    assert(deck.settings().enabled);
    assert(deck.settings().trigger_slot == 2);
    assert(deck.settings().base_note == 60);
    assert(std::fabs(deck.settings().level - 1.5f) < 1e-5f);
    assert(deck.settings().one_shot);
    assert(!deck.settings().loop_slices);

    std::vector<float> frames(512, 0.5f);
    assert(deck.load_frames(2, frames.data(), frames.size(), 48000.0, 60));
    // Recalled chop maps survive content loads (explicit-map policy).
    assert(deck.slot(2).slice_count == 1);
    assert(deck.slot(2).slices[0].end_frame == 512);

    engine.handle_midi_note_on(60, 1.0f, 0, 7);
    assert(deck.active_voices() == 1);
    std::vector<float> out_l(256, 0.0f);
    std::vector<float> out_r(256, 0.0f);
    engine.process_block(nullptr, nullptr, out_l.data(), out_r.data(), 256);
    float peak = 0.0f;
    for (std::size_t i = 0; i < 256; ++i) {
        assert(std::isfinite(out_l[i]));
        peak = std::max(peak, std::fabs(out_l[i]));
    }
    assert(peak > 1e-4f); // recalled deck state carried into DSP

    // A recalled disabled deck must not open new voices in the MIDI path.
    PresetData off;
    engine.load_preset(off);
    assert(!engine.sample_deck().settings().enabled);
    const auto voices_before = engine.sample_deck().active_voices();
    engine.handle_midi_note_on(60, 1.0f, 0, 8);
    assert(engine.sample_deck().active_voices() == voices_before);

    // The VST3 chop-map side channel lands on the same deck map path.
    const std::string side = "\nSD_MAP_2=0:256\n";
    engine.apply_sample_deck_maps(side.data(), side.size());
    assert(engine.sample_deck().slot(2).slice_count == 1);
    assert(engine.sample_deck().slot(2).slices[0].end_frame == 256);
    assert(engine.sample_deck().slot(2).map_explicit);
}
#endif

void test_preset_state_recall() {
    using namespace monkeys_ear;
    PresetData a;
    a.sample_deck_enabled = true;
    a.sample_deck_trigger_slot = 3;
    a.sample_deck_base_note = 48;
    a.sample_deck_level = 1.75f;
    a.sample_deck_attack = 0.05f;
    a.sample_deck_release = 0.3f;
    a.sample_deck_one_shot = false;
    a.sample_deck_loop = true;
    a.sample_deck_slice_counts[3] = 2;
    a.sample_deck_slices[3][0] = {0, 1000};
    a.sample_deck_slices[3][1] = {1000, 2500};

    PresetData fresh;
    assert(fresh.deserialize(a.serialize()));
    assert(fresh.sample_deck_enabled);
    assert(fresh.sample_deck_trigger_slot == 3);
    assert(fresh.sample_deck_base_note == 48);
    assert(std::fabs(fresh.sample_deck_level - 1.75f) < 1e-5f);
    assert(std::fabs(fresh.sample_deck_attack - 0.05f) < 1e-5f);
    assert(std::fabs(fresh.sample_deck_release - 0.3f) < 1e-5f);
    assert(!fresh.sample_deck_one_shot);
    assert(fresh.sample_deck_loop);
    assert(fresh.sample_deck_slice_counts[3] == 2);
    assert(fresh.sample_deck_slices[3][0].start_frame == 0 &&
           fresh.sample_deck_slices[3][0].end_frame == 1000);
    assert(fresh.sample_deck_slices[3][1].start_frame == 1000 &&
           fresh.sample_deck_slices[3][1].end_frame == 2500);

    // Legacy patch without SD_ keys must neutralize a reused instance.
    PresetData reused = a;
    assert(reused.deserialize("NAME=old\n"));
    assert(!reused.sample_deck_enabled);
    assert(reused.sample_deck_trigger_slot == 0);
    assert(reused.sample_deck_base_note == 60);
    assert(reused.sample_deck_one_shot);
    assert(!reused.sample_deck_loop);
    assert(reused.sample_deck_slice_counts[3] == 0);

    // Malformed SD_ scalars fall back to neutral; out-of-range clamps.
    PresetData c;
    assert(c.deserialize("SD_SLOT=9\nSD_BASE_NOTE=999\nSD_LEVEL=99\nSD_ATTACK=9\n"
                         "SD_RELEASE=9\nSD_ONE_SHOT=x\nSD_LOOP=-4\n"));
    assert(c.sample_deck_trigger_slot == kSampleDeckSlots - 1);
    assert(c.sample_deck_base_note == 127);
    assert(std::fabs(c.sample_deck_level - 2.0f) < 1e-6f);
    assert(std::fabs(c.sample_deck_attack - 0.1f) < 1e-6f);
    assert(std::fabs(c.sample_deck_release - 0.5f) < 1e-6f);
    assert(c.sample_deck_one_shot);
    assert(!c.sample_deck_loop);

    // Chop maps are transactional: any malformed pair rejects the whole map.
    PresetData m;
    assert(m.deserialize("SD_MAP_2=0:100,abc:200\n"));
    assert(m.sample_deck_slice_counts[2] == 0);
    assert(m.deserialize("SD_MAP_2=500:100\n"));
    assert(m.sample_deck_slice_counts[2] == 0);
    assert(m.deserialize("SD_MAP_2=0:99999999\n"));
    assert(m.sample_deck_slice_counts[2] == 0);
    assert(m.deserialize("SD_MAP_2=0:100,100:200\n"));
    assert(m.sample_deck_slice_counts[2] == 2);
    assert(m.sample_deck_slices[2][1].start_frame == 100 &&
           m.sample_deck_slices[2][1].end_frame == 200);

    // Deck-map side-channel codec: exact round trip.
    PresetData codec_src;
    codec_src.sample_deck_slice_counts[2] = 2;
    codec_src.sample_deck_slices[2][0] = {0, 256};
    codec_src.sample_deck_slices[2][1] = {256, 700};
    codec_src.sample_deck_slice_counts[7] = 1;
    codec_src.sample_deck_slices[7][0] = {10, 20};
    const std::string codec = codec_src.serialize_deck_maps();
    PresetData codec_out;
    codec_out.apply_deck_maps(codec.data(), codec.size());
    assert(codec_out.sample_deck_slice_counts[2] == 2);
    assert(codec_out.sample_deck_slices[2][0].start_frame == 0 &&
           codec_out.sample_deck_slices[2][0].end_frame == 256);
    assert(codec_out.sample_deck_slices[2][1].start_frame == 256 &&
           codec_out.sample_deck_slices[2][1].end_frame == 700);
    assert(codec_out.sample_deck_slice_counts[7] == 1);

    // Line-transactional like deserialize: a malformed pair rejects only its
    // own slot's map, and an empty side channel neutralizes everything.
    const std::string mixed = "\nSD_MAP_2=0:256,bad:700\nSD_MAP_7=10:20\n";
    codec_out.apply_deck_maps(mixed.data(), mixed.size());
    assert(codec_out.sample_deck_slice_counts[2] == 0);
    assert(codec_out.sample_deck_slice_counts[7] == 1);
    codec_out.apply_deck_maps("", 0);
    assert(codec_out.sample_deck_slice_counts[7] == 0);
}

void test_param_snapshot_round_trip() {
    using namespace monkeys_ear;
    PresetData a;
    a.sample_deck_enabled = true;
    a.sample_deck_trigger_slot = 5;
    a.sample_deck_base_note = 36;
    a.sample_deck_level = 1.25f;
    a.sample_deck_attack = 0.02f;
    a.sample_deck_release = 0.25f;
    a.sample_deck_one_shot = false;
    a.sample_deck_loop = true;

    std::array<float, monkeys_ear::ui::kPresetParamCount> norm{};
    norm.fill(0.0f);
    ui::emit_preset_params(a, [&](int id, float value) {
        if (id >= 0 && id < static_cast<int>(norm.size())) norm[static_cast<std::size_t>(id)] = value;
    });
    PresetData b = ui::preset_from_params([&](int id) {
        return norm[static_cast<std::size_t>(id)];
    });
    assert(b.sample_deck_enabled);
    assert(b.sample_deck_trigger_slot == 5);
    assert(b.sample_deck_base_note == 36);
    assert(std::fabs(b.sample_deck_level - 1.25f) < 1e-4f);
    assert(std::fabs(b.sample_deck_attack - 0.02f) < 1e-4f);
    assert(std::fabs(b.sample_deck_release - 0.25f) < 1e-4f);
    assert(!b.sample_deck_one_shot);
    assert(b.sample_deck_loop);

    // Out-of-range host values clamp instead of corrupting deck state.
    PresetData c = ui::preset_from_params([&](int id) {
        if (id == 262) return 2.0f;
        if (id == 263) return -1.0f;
        return norm[static_cast<std::size_t>(id)];
    });
    assert(std::fabs(c.sample_deck_level - 2.0f) < 1e-6f);
    assert(c.sample_deck_attack == 0.0f);
}

} // namespace

void* operator new(std::size_t size) {
    ++g_total_allocations;
    void* p = std::malloc(size ? size : 1);
    if (!p) throw std::bad_alloc{};
    return p;
}

void* operator new[](std::size_t size) {
    ++g_total_allocations;
    void* p = std::malloc(size ? size : 1);
    if (!p) throw std::bad_alloc{};
    return p;
}

void operator delete(void* p) noexcept {
    std::free(p);
}

void operator delete(void* p, std::size_t) noexcept {
    std::free(p);
}

void operator delete[](void* p) noexcept {
    std::free(p);
}

void operator delete[](void* p, std::size_t) noexcept {
    std::free(p);
}

int main() {
    test_load_frames_and_trigger();
    test_pitch_ratio();
    test_interpolation();
    test_sustained_release_and_loop();
    test_slices();
    test_transactional_rejection();
    test_capture_commit();
    test_capture_abort_discards();
    test_wav_round_trip();
    test_zero_allocation_process();
#ifdef MONKEYS_EAR_SAMPLE_INTEGRATION
    test_engine_integration();
    test_engine_preset_recall();
#endif
    test_preset_state_recall();
    test_param_snapshot_round_trip();
    std::printf("sample deck probes passed\n");
    return 0;
}
