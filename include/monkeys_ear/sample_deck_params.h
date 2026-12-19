#pragma once

// Monkey's Ear — single source of truth for the sample-deck parameter block
// (engine parameter surface 259..266). Engine dispatch, the VST3 preset
// parameter projection, and host metadata all derive from this header so a
// mapping change can never drift between copies.
//
// Normalized conventions: [0..1] throughout. Time parameters use a squared
// map (fine resolution near zero). Decode clamps its input so hostile host
// values land on bounds instead of corrupting deck state.

#include "monkeys_ear/preset.h"
#include "monkeys_ear/types.h"

#include <algorithm>
#include <cmath>

namespace monkeys_ear {

// The engine parameter surface for the sample deck. Append-only: new deck
// parameters continue after kLast.
constexpr int kSampleDeckParamFirst = 259;
constexpr int kSampleDeckParamLast  = 266;

namespace sd_param {

inline float encode(const PresetData& p, int id) {
    switch (id) {
        case 259: return p.sample_deck_enabled ? 1.0f : 0.0f;
        case 260: return static_cast<float>(std::clamp(p.sample_deck_trigger_slot, 0, kSampleDeckSlots - 1)) /
                         static_cast<float>(kSampleDeckSlots - 1);
        case 261: return static_cast<float>(std::clamp(p.sample_deck_base_note, 0, 127)) / 127.0f;
        case 262: return clamp(p.sample_deck_level, 0.0f, 2.0f) * 0.5f;
        case 263: return std::sqrt(clamp(p.sample_deck_attack, 0.0f, 0.1f) / 0.1f);
        case 264: return std::sqrt(clamp(p.sample_deck_release, 0.0f, 0.5f) / 0.5f);
        case 265: return p.sample_deck_one_shot ? 1.0f : 0.0f;
        case 266: return p.sample_deck_loop ? 1.0f : 0.0f;
        default:  return 0.0f;
    }
}

inline void decode(PresetData& p, int id, float value) {
    const float v = clamp(value, 0.0f, 1.0f);
    switch (id) {
        case 259: p.sample_deck_enabled = v >= 0.5f; break;
        case 260: p.sample_deck_trigger_slot =
            std::clamp(static_cast<int>(std::lround(v * static_cast<float>(kSampleDeckSlots - 1))),
                       0, kSampleDeckSlots - 1);
            break;
        case 261: p.sample_deck_base_note = std::clamp(static_cast<int>(std::lround(v * 127.0f)), 0, 127); break;
        case 262: p.sample_deck_level = v * 2.0f; break;
        case 263: p.sample_deck_attack = v * v * 0.1f; break;
        case 264: p.sample_deck_release = v * v * 0.5f; break;
        case 265: p.sample_deck_one_shot = v >= 0.5f; break;
        case 266: p.sample_deck_loop = v >= 0.5f; break;
        default: break;
    }
}

// Discrete host steps (VST3 stepCount): 0 = continuous, N = N+1 positions.
constexpr int step_count(int id) {
    switch (id) {
        case 259: return 1;    // Enable: Off/On
        case 260: return kSampleDeckSlots - 1; // Trigger Slot: 8 positions
        case 261: return 127;  // Base Note: 128 keys
        case 265: return 1;    // One-Shot
        case 266: return 1;    // Slice Loop
        default:  return 0;    // Level / Attack / Release continuous
    }
}

inline const char* title(int id) {
    switch (id) {
        case 259: return "SAMPLE: Enable";
        case 260: return "SAMPLE: Trigger Slot";
        case 261: return "SAMPLE: Base Note";
        case 262: return "SAMPLE: Level";
        case 263: return "SAMPLE: Attack";
        case 264: return "SAMPLE: Release";
        case 265: return "SAMPLE: One-Shot";
        case 266: return "SAMPLE: Slice Loop";
        default:  return "SAMPLE: Unknown";
    }
}

} // namespace sd_param
} // namespace monkeys_ear
