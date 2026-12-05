#pragma once

// Wave 3: zero-allocation sample loading / capture playback deck.
// Product owner: the DUST & SWING capture -> chop -> play -> resample loop and
// the future mobile sample/clip engine on the shared C++ core. Mono fixed-
// capacity slots, slice maps, a fixed voice pool and live capture commit.
//
// Thread contract (mirrors the pattern/stem owners):
//   Audio thread   : trigger_note / trigger_slice / release_* / all_notes_off /
//                    process_sample / capture_* / reset. Never allocates,
//                    locks, or performs file or console IO.
//   Managed thread : load_frames / load_wav_file / set_slices / set_settings.
//                    Permitted only while the target slot has no sounding
//                    voice and no capture is armed into it; otherwise the
//                    call is rejected transactionally and the previously
//                    committed slot content is preserved unchanged.
//   capture_stop() commits captured audio as the slot's new committed
//   content (an empty capture never destroys previous content);
//   capture_abort() and reset() discard partial captures without ever
//   publishing them. WAV decoding is offline-only, like WavWriter.

#include "monkeys_ear/types.h"

#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace monkeys_ear {

constexpr int kSampleDeckSlots = 8;
constexpr int kSampleDeckVoices = 16;
constexpr int kSampleDeckSlices = 32;
constexpr std::size_t kSampleSlotMaxFrames = 262144; // ~5.5 s mono @ 48 kHz
constexpr int kSampleDeckNoteIdBase = 20000; // own note-id namespace (pattern uses >= 10000)

// Bit-level IEEE check; std::isfinite may be folded away under -ffast-math.
inline bool sample_finite(float v) noexcept {
    return (std::bit_cast<std::uint32_t>(v) & 0x7f800000u) != 0x7f800000u;
}

struct SampleSlice {
    std::uint32_t start_frame = 0;
    std::uint32_t end_frame = 0; // exclusive
};

struct SampleDeckSettings {
    bool enabled = false;
    bool trigger_from_midi = true; // note_on triggers mapped slices, layered with the synth
    int trigger_slot = 0;          // slot whose slice map MIDI notes address
    int base_note = 60;            // slice index = note - base_note
    float level = 1.0f;            // 0..2 deck output level
    float attack_seconds = 0.002f; // <= 0 snaps
    float release_seconds = 0.008f;// <= 0 snaps
    bool one_shot = true;          // note-off ignored; slice end releases
    bool loop_slices = false;      // loop inside the slice while held (ignored for one-shots)

    bool operator==(const SampleDeckSettings& o) const noexcept {
        return enabled == o.enabled && trigger_from_midi == o.trigger_from_midi &&
               trigger_slot == o.trigger_slot && base_note == o.base_note &&
               std::abs(level - o.level) < 1e-5f &&
               std::abs(attack_seconds - o.attack_seconds) < 1e-5f &&
               std::abs(release_seconds - o.release_seconds) < 1e-5f &&
               one_shot == o.one_shot && loop_slices == o.loop_slices;
    }
};

struct SampleSlot {
    std::vector<float> frames; // preallocated at construction; never resized on the audio thread
    std::size_t frame_count = 0;
    double source_rate = 48000.0;
    int root_note = 60;
    std::array<SampleSlice, kSampleDeckSlices> slices{};
    int slice_count = 0;
    bool map_explicit = false; // user/preset chop map survives content loads
    bool valid = false;
};

namespace sample_deck_detail {

inline float read_pcm16(const unsigned char* p) noexcept {
    const std::int16_t v = static_cast<std::int16_t>(
        static_cast<std::uint16_t>(p[0]) | (static_cast<std::uint16_t>(p[1]) << 8));
    return static_cast<float>(v) / 32768.0f;
}

inline float read_pcm24(const unsigned char* p) noexcept {
    std::int32_t v = static_cast<std::int32_t>(p[0]) |
                     (static_cast<std::int32_t>(p[1]) << 8) |
                     (static_cast<std::int32_t>(p[2]) << 16);
    if (v & 0x800000) v |= ~0xFFFFFF; // sign extend
    return static_cast<float>(v) / 8388608.0f;
}

inline float read_pcm32(const unsigned char* p) noexcept {
    const std::int32_t v = static_cast<std::int32_t>(
        static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) |
        (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24));
    return static_cast<float>(v) / 2147483648.0f;
}

inline float read_float32(const unsigned char* p) noexcept {
    const std::uint32_t bits = static_cast<std::uint32_t>(p[0]) |
                               (static_cast<std::uint32_t>(p[1]) << 8) |
                               (static_cast<std::uint32_t>(p[2]) << 16) |
                               (static_cast<std::uint32_t>(p[3]) << 24);
    return std::bit_cast<float>(bits);
}

} // namespace sample_deck_detail

class SampleDeck final {
public:
    SampleDeck() {
        for (auto& slot : slots_) slot.frames.resize(kSampleSlotMaxFrames, 0.0f);
    }

    void prepare(double sample_rate) noexcept {
        sample_rate_ = (sample_finite(static_cast<float>(sample_rate)) && sample_rate >= 8000.0)
                           ? sample_rate : 48000.0;
        reset();
    }

    void reset() noexcept {
        for (auto& v : voices_) v = SampleVoice{};
        active_voice_count_ = 0;
        capture_abort();
    }

    // ---- managed thread -------------------------------------------------

    void set_settings(const SampleDeckSettings& next) noexcept {
        SampleDeckSettings clean = next;
        clean.trigger_slot = std::clamp(clean.trigger_slot, 0, kSampleDeckSlots - 1);
        clean.base_note = std::clamp(clean.base_note, 0, 127);
        if (!sample_finite(clean.level)) clean.level = 1.0f;
        clean.level = clamp(clean.level, 0.0f, 2.0f);
        if (!sample_finite(clean.attack_seconds) || clean.attack_seconds < 0.0f) clean.attack_seconds = 0.0f;
        if (!sample_finite(clean.release_seconds) || clean.release_seconds < 0.0f) clean.release_seconds = 0.0f;
        settings_ = clean;
    }

    const SampleDeckSettings& settings() const noexcept { return settings_; }

    // Transactional commit of new slot content. Rejects invalid frames
    // (non-finite by IEEE bits), invalid counts/rates, and slots currently
    // sounding or capturing; a rejected call leaves the slot untouched.
    bool load_frames(int slot, const float* mono_frames, std::size_t count,
                     double source_rate, int root_note) {
        if (slot < 0 || slot >= kSampleDeckSlots || mono_frames == nullptr) return false;
        if (count == 0 || count > kSampleSlotMaxFrames) return false;
        if (!(source_rate >= 8000.0 && source_rate <= 384000.0)) return false;
        if (!sample_finite(static_cast<float>(source_rate))) return false;
        if (slot_busy(slot)) return false;
        for (std::size_t i = 0; i < count; ++i) {
            if (!sample_finite(mono_frames[i])) return false;
        }
        SampleSlot& s = slots_[slot];
        std::memcpy(s.frames.data(), mono_frames, count * sizeof(float));
        s.frame_count = count;
        s.source_rate = source_rate;
        s.root_note = std::clamp(root_note, 0, 127);
        if (!s.map_explicit) {
            s.slices[0].start_frame = 0;
            s.slices[0].end_frame = static_cast<std::uint32_t>(count);
            s.slice_count = 1;
        }
        s.valid = true;
        return true;
    }

    // Transactional slice-map commit for chopping captured/loaded audio.
    // Transactional slice-map commit. The map is a property of the slot and
    // may arrive before content (preset recall); bounds validate against the
    // slot capacity here and against loaded content at trigger time. A new
    // map replaces the previous one atomically and survives later content
    // loads; captures always start with a fresh whole-slot map.
    bool set_slices(int slot, const SampleSlice* slices, int count) {
        if (slot < 0 || slot >= kSampleDeckSlots) return false;
        if (count == 0) { // explicit reset to the whole-slot map
            SampleSlot& s = slots_[slot];
            s.slices[0].start_frame = 0;
            s.slices[0].end_frame = s.frame_count;
            s.slice_count = 1;
            s.map_explicit = false;
            return true;
        }
        if (slices == nullptr) return false;
        if (count < 1 || count > kSampleDeckSlices) return false;
        for (int i = 0; i < count; ++i) {
            if (slices[i].start_frame >= slices[i].end_frame) return false;
            if (slices[i].end_frame > kSampleSlotMaxFrames) return false;
        }
        for (int i = 0; i < count; ++i) slots_[slot].slices[static_cast<std::size_t>(i)] = slices[i];
        slots_[slot].slice_count = count;
        slots_[slot].map_explicit = true;
        return true;
    }

    // Offline-only WAV intake (PCM 16/24/32 or IEEE float 32, mono or stereo
    // downmixed to mono). Any invalid/non-finite content rejects the whole
    // file transactionally.
    bool load_wav_file(int slot, const std::string& path) {
        if (slot < 0 || slot >= kSampleDeckSlots || slot_busy(slot)) return false;
        std::ifstream file(path, std::ios::binary);
        if (!file) return false;
        char riff[12]{};
        file.read(riff, 12);
        if (!file || std::memcmp(riff, "RIFF", 4) != 0 || std::memcmp(riff + 8, "WAVE", 4) != 0)
            return false;
        std::uint16_t format = 0, channels = 0, bits = 0;
        std::uint32_t rate = 0;
        std::vector<unsigned char> data;
        while (file) {
            char id[8]{};
            file.read(id, 8);
            if (!file) break;
            const std::uint32_t chunk_size =
                static_cast<std::uint32_t>(static_cast<unsigned char>(id[4])) |
                (static_cast<std::uint32_t>(static_cast<unsigned char>(id[5])) << 8) |
                (static_cast<std::uint32_t>(static_cast<unsigned char>(id[6])) << 16) |
                (static_cast<std::uint32_t>(static_cast<unsigned char>(id[7])) << 24);
            if (std::memcmp(id, "fmt ", 4) == 0) {
                std::array<unsigned char, 16> fmt{};
                if (chunk_size < 16) return false;
                file.read(reinterpret_cast<char*>(fmt.data()), 16);
                if (!file) return false;
                if (chunk_size > 16) file.seekg(chunk_size - 16, std::ios::cur);
                format = static_cast<std::uint16_t>(fmt[0] | (fmt[1] << 8));
                channels = static_cast<std::uint16_t>(fmt[2] | (fmt[3] << 8));
                rate = static_cast<std::uint32_t>(fmt[4]) | (static_cast<std::uint32_t>(fmt[5]) << 8) |
                       (static_cast<std::uint32_t>(fmt[6]) << 16) | (static_cast<std::uint32_t>(fmt[7]) << 24);
                bits = static_cast<std::uint16_t>(fmt[14] | (fmt[15] << 8));
            } else if (std::memcmp(id, "data", 4) == 0) {
                data.resize(chunk_size);
                file.read(reinterpret_cast<char*>(data.data()), chunk_size);
                if (!file) return false;
            } else {
                file.seekg(chunk_size + (chunk_size & 1u), std::ios::cur);
            }
        }
        if (channels < 1 || channels > 2 || rate < 8000 || rate > 384000) return false;
        const bool pcm16 = format == 1 && bits == 16;
        const bool pcm24 = format == 1 && bits == 24;
        const bool pcm32 = format == 1 && bits == 32;
        const bool f32 = format == 3 && bits == 32;
        if (!(pcm16 || pcm24 || pcm32 || f32)) return false;
        const std::size_t bytes_per = bits / 8u;
        const std::size_t frame_bytes = bytes_per * channels;
        if (frame_bytes == 0 || data.size() < frame_bytes) return false;
        const std::size_t frames_avail = data.size() / frame_bytes;
        if (frames_avail == 0 || frames_avail > kSampleSlotMaxFrames) return false;

        std::vector<float> mono(frames_avail, 0.0f);
        for (std::size_t f = 0; f < frames_avail; ++f) {
            float acc = 0.0f;
            for (std::uint16_t c = 0; c < channels; ++c) {
                const unsigned char* p = data.data() + f * frame_bytes + c * bytes_per;
                float v = 0.0f;
                if (pcm16) v = sample_deck_detail::read_pcm16(p);
                else if (pcm24) v = sample_deck_detail::read_pcm24(p);
                else if (pcm32) v = sample_deck_detail::read_pcm32(p);
                else v = sample_deck_detail::read_float32(p);
                if (!sample_finite(v)) return false;
                acc += v;
            }
            mono[f] = acc / static_cast<float>(channels);
        }
        return load_frames(slot, mono.data(), mono.size(), static_cast<double>(rate), 60);
    }

    // True while any voice sounds on the slot or a capture is armed into it.
    // Managed-thread mutations of such a slot are rejected.
    bool slot_busy(int slot) const noexcept {
        if (slot < 0 || slot >= kSampleDeckSlots) return true;
        if (capturing_ && capture_slot_ == slot) return true;
        for (const auto& v : voices_) {
            if (v.active && v.slot == slot) return true;
        }
        return false;
    }

    // ---- audio thread ---------------------------------------------------

    // Note -> slice map: a note addresses the slot's chop map when the mapped
    // slice exists; otherwise it plays the whole slot transposed (MPC-style
    // chopping and pitched instrument behaviour in one mapping).
    bool trigger_note(int note, float velocity, int note_id) {
        const SampleSlot& s = slots_[settings_.trigger_slot];
        int slice = note - settings_.base_note;
        if (slice < 0 || slice >= s.slice_count) slice = 0;
        return trigger_slice(settings_.trigger_slot, slice, velocity, note_id,
                             settings_.one_shot, note);
    }

    // note < 0 derives the pitch note from the slice map (base_note + slice).
    bool trigger_slice(int slot, int slice, float velocity, int note_id,
                       bool one_shot, int note = -1) {
        if (slot < 0 || slot >= kSampleDeckSlots || slice < 0) return false;
        if (!sample_finite(velocity)) return false;
        velocity = clamp(velocity, 0.0f, 1.0f);
        const SampleSlot& s = slots_[slot];
        if (!s.valid || slice >= s.slice_count) return false;
        if (capturing_ && capture_slot_ == slot) return false;
        if (s.slices[slice].start_frame >= s.slices[slice].end_frame) return false;
        if (s.slices[slice].end_frame > s.frame_count) return false; // content bound at trigger

        SampleVoice* v = nullptr;
        for (auto& candidate : voices_) {
            if (!candidate.active) { v = &candidate; break; }
        }
        if (v == nullptr) { // steal the oldest sounding voice
            v = &voices_[0];
            for (auto& candidate : voices_) {
                if (candidate.age_stamp < v->age_stamp) v = &candidate;
            }
            --active_voice_count_;
        }
        v->slot = slot;
        v->slice = slice;
        v->note_id = note_id;
        v->trigger_note = note >= 0 ? note : settings_.base_note + slice;
        v->phase = static_cast<double>(s.slices[slice].start_frame);
        const double pitch_ratio = std::pow(2.0, (v->trigger_note - s.root_note) / 12.0);
        v->rate = pitch_ratio * (s.source_rate / sample_rate_);
        if (!sample_finite(static_cast<float>(v->rate)) || v->rate <= 0.0) v->rate = 1.0;
        v->gain = velocity;
        v->env = (settings_.attack_seconds <= 0.0f) ? 1.0f : 0.0f;
        v->env_target = 1.0f;
        v->env_coeff = envelope_coeff(settings_.attack_seconds);
        v->one_shot = one_shot;
        v->releasing = false;
        v->active = true;
        v->age_stamp = ++age_counter_;
        ++active_voice_count_;
        return true;
    }

    // Note-off releases sustained voices; one-shot voices ignore note-off
    // (panic paths use all_notes_off, which releases everything).
    void release_note_id(int note_id) noexcept {
        for (auto& v : voices_) {
            if (v.active && !v.one_shot && v.note_id == note_id) begin_release(v);
        }
    }

    void release_note(int note) noexcept {
        for (auto& v : voices_) {
            if (v.active && !v.one_shot && v.trigger_note == note) begin_release(v);
        }
    }

    void all_notes_off() noexcept {
        for (auto& v : voices_) {
            if (v.active) begin_release(v);
        }
    }

    // Renders one mono frame. input_frame feeds an armed capture only.
    float process_sample(float input_frame) noexcept {
        if (capturing_) {
            SampleSlot& s = slots_[capture_slot_];
            if (capture_pos_ < s.frames.size()) {
                s.frames[capture_pos_++] = sample_finite(input_frame) ? input_frame : 0.0f;
            }
            if (capture_pos_ >= s.frames.size()) capture_stop();
        }
        if (active_voice_count_ == 0) return 0.0f;

        float sum = 0.0f;
        for (auto& v : voices_) {
            if (!v.active) continue;
            const SampleSlot& s = slots_[v.slot];
            const SampleSlice& region = s.slices[v.slice];
            const std::uint32_t start = region.start_frame;
            const std::uint32_t end = region.end_frame;
            const bool looping = settings_.loop_slices && !v.one_shot;

            if (v.phase >= static_cast<double>(end)) {
                if (looping && end > start) {
                    const double span = static_cast<double>(end - start);
                    v.phase = start + std::fmod(v.phase - static_cast<double>(start), span);
                } else if (!v.releasing) {
                    begin_release(v);
                }
            }

            if (v.phase < static_cast<double>(end)) {
                const auto i0 = static_cast<std::uint32_t>(v.phase);
                const std::uint32_t clamped = std::min(i0, end - 1);
                const std::uint32_t i1 = std::min(clamped + 1, end - 1);
                const float frac = static_cast<float>(v.phase - static_cast<double>(clamped));
                const float a = s.frames[clamped];
                const float b = s.frames[i1];
                sum += lerp(a, b, frac) * v.gain * v.env;
                v.phase += v.rate;
            }

            v.env += (v.env_target - v.env) * v.env_coeff;
            if (v.releasing && v.env < 1e-4f) {
                v.active = false;
                --active_voice_count_;
            }
        }
        return sanitize(sum * settings_.level);
    }

    // Capture arms slot recording from the next process_sample input. Capture
    // runs on the audio thread; commit happens exactly once at capture_stop().
    bool capture_arm(int slot) noexcept {
        if (slot < 0 || slot >= kSampleDeckSlots) return false;
        if (capturing_ || slot_busy(slot)) return false;
        capturing_ = true;
        capture_slot_ = slot;
        capture_pos_ = 0;
        return true;
    }

    void capture_stop() noexcept {
        if (!capturing_) return;
        const std::size_t captured = capture_pos_;
        capturing_ = false;
        capture_pos_ = 0;
        if (captured == 0) return; // empty capture never destroys committed content
        SampleSlot& s = slots_[capture_slot_];
        s.frame_count = captured;
        s.source_rate = sample_rate_;
        s.slices[0].start_frame = 0;
        s.slices[0].end_frame = static_cast<std::uint32_t>(captured);
        s.slice_count = 1;
        s.map_explicit = false; // fresh performance: whole-slot map
        s.valid = true;
    }

    void capture_abort() noexcept {
        capturing_ = false;
        capture_pos_ = 0;
    }

    bool capturing() const noexcept { return capturing_; }
    std::size_t captured_frames() const noexcept { return capture_pos_; }
    int active_voices() const noexcept { return active_voice_count_; }
    double sample_rate() const noexcept { return sample_rate_; }

    const SampleSlot& slot(int index) const { return slots_[index]; }

private:
    struct SampleVoice {
        int slot = -1;
        int slice = 0;
        int note_id = -1;
        int trigger_note = -1;
        double phase = 0.0;
        double rate = 1.0;
        float gain = 1.0f;
        float env = 0.0f;
        float env_target = 0.0f;
        float env_coeff = 1.0f;
        std::uint64_t age_stamp = 0;
        bool one_shot = true;
        bool releasing = false;
        bool active = false;
    };

    float envelope_coeff(float seconds) const noexcept {
        if (seconds <= 0.0f) return 1.0f;
        return 1.0f - std::exp(-1.0f / (static_cast<float>(sample_rate_) * seconds));
    }

    void begin_release(SampleVoice& v) noexcept {
        v.releasing = true;
        v.env_target = 0.0f;
        v.env_coeff = envelope_coeff(settings_.release_seconds);
    }

    std::array<SampleSlot, kSampleDeckSlots> slots_{};
    std::array<SampleVoice, kSampleDeckVoices> voices_{};
    SampleDeckSettings settings_{};
    double sample_rate_ = 48000.0;
    int active_voice_count_ = 0;
    std::uint64_t age_counter_ = 0;
    bool capturing_ = false;
    int capture_slot_ = -1;
    std::size_t capture_pos_ = 0;
};

} // namespace monkeys_ear
