#pragma once

#include "monkeys_ear/types.h"
#include "monkeys_ear/sound_space.h"
#include "monkeys_ear/audio_input.h"
#include "monkeys_ear/tube_rack.h"
#include "monkeys_ear/sample_deck.h"
#include <string>
#include <array>
#include <cstring>
#include <ostream>

namespace monkeys_ear {

struct PresetName {
    std::array<char,64> value{};
    PresetName(const char* text="") { assign(text); }
    void assign(const char* text) { value.fill(0); if(text) std::strncpy(value.data(),text,value.size()-1); }
    PresetName& operator=(const char* text) { assign(text); return *this; }
    PresetName& operator=(const std::string& text) { assign(text.c_str()); return *this; }
    const char* c_str() const { return value.data(); }
    bool operator==(const PresetName& other) const { return value==other.value; }
    bool operator==(const char* other) const { return std::strcmp(value.data(),other)==0; }
};
inline std::ostream& operator<<(std::ostream& out,const PresetName& name){return out<<name.c_str();}

enum MacroId {
    MACRO_CUTOFF = 0,     // Macro 1: Brightness / Filter Cutoff
    MACRO_RESONANCE = 1,  // Macro 2: Bite / Filter Resonance
    MACRO_DRIVE = 2,      // Macro 3: Heat / Tube Saturation
    MACRO_BODY = 3,       // Macro 4: Body / Cabinet Resonance
    MACRO_DELAY = 4,      // Macro 5: Echo / Stereo Delay Mix & Time
    MACRO_SPACE = 5,      // Macro 6: Space / FDN Reverb Depth & Decay
    MACRO_MIC_BLEND = 6,  // Macro 7: Mic Blend / Live Input Mix
    MACRO_CHARACTER = 7,  // Macro 8: Character / Dynamic Memory Sag
    NUM_MACROS = 8
};

struct PresetData {
    PresetName name;
    std::array<float, NUM_MACROS> macros;
    float master_gain_db;
    int synth_waveform;
    float sub_mix;
    float fundamental_mix;
    int sub_ratio_denominator;
    float sub_phase;
    bool sub_polarity_inverted;
    float sub_saturation;
    float sub_envelope_amount;
    float source_level;
    float character_level;
    float noise_mix;
    float amp_attack;
    float amp_decay;
    float amp_sustain;
    float amp_release;
    float filter_attack;
    float filter_decay;
    float filter_sustain;
    float filter_release;
    float filter_env_amount;

    // Advanced Sound Construction & Cody's Mathematical State
    float osc_fm_amount;       // 0.0 to 1.0 (Phase Modulation cross-depth)
    int osc2_semi;             // -24 to +24 semitones
    bool osc_hard_sync;        // Sync Osc1 to Osc2
    float state_resistance;    // 0.0 to 1.0 (rho: history & strain opposing force)
    float state_repulsion;     // 0.0 to 1.0 (k_repel: negative-gravity soft-core repulsion)
    float state_coupling;      // 0.0 to 1.0 (signed phase-resonance coupling)
    float state_persistence;   // 0.0 to 1.0 (multiscale macro memory ratio)
    bool state_enabled;        // true = stateful body active; false = conventional baseline
    float lfo1_rate_hz;        // 0.05 to 30.0 Hz
    float lfo1_depth;          // 0.0 to 1.0
    int input_route_mode;      // 0 = Synth only, 1 = Blend, 2 = External audio direct

    // Two-pass ZDF filter architecture
    int filter_mode_a;
    int filter_mode_b;
    float filter_cutoff_b_hz;
    float filter_resonance_b;
    float filter_drive;
    float filter_wet;
    int filter_routing;
    bool filter_slope_a_24db;
    bool filter_slope_b_24db;
    float filter_key_tracking;

    // Four-band production EQ (type, frequency, gain and Q per band)
    std::array<int, 4> eq_type;
    std::array<float, 4> eq_frequency_hz;
    std::array<float, 4> eq_gain_db;
    std::array<float, 4> eq_q;
    bool eq_bypass;
    bool eq_gain_compensation;

    // Bounded motion matrix: sources remain conventional unless state depths are used.
    int lfo1_waveform;
    float motion_curve;
    float mod_lfo_cutoff;
    float mod_lfo_resonance;
    float mod_lfo_fm;
    float mod_lfo_sub_blend;
    float mod_lfo_drive;
    float mod_lfo_eq_frequency;
    float mod_lfo_eq_gain;
    float mod_state_direction_filter;
    float mod_state_fast_fm;
    float mod_state_slow_balance;
    float mod_state_slow_resonator;
    float mod_audio_envelope_drive;

    // Performance architecture
    bool mono_mode;
    bool legato;
    float portamento_seconds;
    float pitch_bend_range;
    float vibrato_depth_semitones;
    float velocity_tone;
    float aftertouch_filter;
    float aftertouch_drive;

    // Bounded Sound Space: independent local pitch/partial/modal freedom plus
    // four generic source -> destination relationships. Appended for recall compatibility.
    SoundSpaceControls sound_space;

    // Appended vocal expression state preserves every legacy preset field.
    VocalExpressionControls vocal_expression;

    // Four tube positions within the same instrument patch, off for old presets.
    TubeRackControls tube_rack;

    // Optional musical-tempo subdivisions of the existing LFO (free Hz retained).
    bool lfo_tempo_sync = false;
    float tempo_bpm = 120.0f;
    int lfo_subdivision = 4;
    bool lfo_follow_host_tempo = false; // opt-in; legacy patches remain manual
    float lfo_groove = 0.0f;            // 0 = straight, 1 = 75/25 phase swing
    // Gestural XY: optional coupling of the existing motion and timbre paths.
    // Legacy patches serialize neither key and therefore stay exactly neutral.
    float performance_drift = 0.0f;
    float performance_fracture = 0.0f;

    // Deep Oscillator Morph & Custom Waveform Generator (178..191)
    int wave_a_family = 0;       // 0=Core(synth_waveform), 1=Formant, 2=BrassFold, 3=Organ, 4=GlassBell, 5=Generator
    int wave_b = 4;              // 0..8 (WaveFamily::Formant)
    float wave_morph = 0.0f;     // 0..1 continuous A -> B morph
    float phase_warp = 0.5f;     // 0..1 asymmetric phase distortion / PWM
    float wave_fold = 0.0f;      // 0..1 sine/Chebyshev wavefold
    int osc_unison = 1;          // 1..5 oscillator unison strands
    float unison_detune_cents = 12.0f; // 0..50 cents
    float sub_harmonics = 0.0f;  // 0..1 pure sine -> harmonic sub octave
    float env_to_morph = 0.0f;   // -1..1 filter envelope -> wave morph
    float lfo_to_morph = 0.0f;   // 0..1 LFO -> wave morph
    float gen_shape = 0.25f;     // 0..1 waveform generator archetype shape
    float gen_odd_even = 0.50f;  // 0..1 generator odd vs even harmonics
    float gen_tilt = 0.55f;      // 0..1 generator spectral tilt / brightness
    float gen_formant = 0.35f;   // 0..1 generator formant peak focus

    // Onion Skin EQ (192..197)
    bool onion_enabled = false;
    int onion_intent = 1;        // 0=Equal, 1=Yield, 2=Preserve
    float onion_amount = 0.65f;
    float onion_sensitivity = 0.55f;
    float onion_low_protect = 0.70f;
    float onion_transient_protect = 0.60f;

    // Ecosystem Lock-Free Link (198..201)
    int eco_mode = 1;            // 0=Off, 1=Publish, 2=Follow, 3=Link(Pub+Sub)
    int eco_slot = 0;            // 0..7 -> Ch 1..8
    float eco_peer_weight = 0.75f;
    float eco_pitch_follow = 0.0f;

    // Deep Oscillator, H1..H8 Generator & Morph Curve (params 202..217)
    int osc2_wave = 0;             // 0 = Match Osc1, 1..9 = WaveFamily 0..8
    float osc2_fine_cents = 7.0f;  // [-50..+50] cents (7.0 neutral)
    float ring_mod_mix = 0.0f;     // [0..1]
    float unison_width = 0.65f;    // [0..1]
    float analog_drift = 0.0f;     // [0..1]
    std::array<float, 8> gen_harmonics{{0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}};
    float auto_morph_rate = 0.0f;  // [0..8] Hz
    int morph_curve = 0;           // 0 = Linear, 1 = S-Curve, 2 = EqualPwr, 3 = Step-8
    float osc_balance = 0.50f;     // [0..1] 0=Osc1 heavy, 1=Osc2 heavy

    // 24-Band Psychoacoustic ERB Onion-Skin & Surgical Sculpt EQ (params 218..244)
    float onion_tilt_db = 0.0f;    // [-6..+6] dB
    float onion_q_focus = 1.85f;   // [0.85..4.5]
    float onion_air_db = 0.0f;     // [-6..+6] dB
    float onion_harmonic_protect = 0.0f; // [0..1] F0/H2/H3 harmonic guard
    std::array<float, 24> onion_band_db{};

    // Optional in-engine zero-alloc Pattern Sequencer controls (params 252..258)
    bool pattern_enabled = false;
    int pattern_index = 0;         // 0..7 built-in musical patterns
    int pattern_steps = 16;        // 1..32 steps (odd meters supported)
    int pattern_division = 3;      // 0=1/4, 1=1/8, 2=1/8T, 3=1/16, 4=1/16T, 5=1/32
    float pattern_quantize = 1.0f; // 0..1 non-destructive quantization strength
    float pattern_gate = 0.65f;    // 0.1..1.0 note gate ratio
    int pattern_transpose = 0;     // -12..+12 semitones

    // Wave 3 SampleDeck behavior + chop-map recall (params 259..266). Legacy
    // patches serialize neither key and stay exactly neutral (deck disabled).
    // Slot sample content is never serialized: behavior and slice maps only.
    bool sample_deck_enabled = false;
    int sample_deck_trigger_slot = 0;   // 0..7
    int sample_deck_base_note = 60;     // 0..127
    float sample_deck_level = 1.0f;     // 0..2
    float sample_deck_attack = 0.002f;  // 0..0.1 s
    float sample_deck_release = 0.008f; // 0..0.5 s
    bool sample_deck_one_shot = true;
    bool sample_deck_loop = false;
    std::array<int, kSampleDeckSlots> sample_deck_slice_counts{};
    std::array<std::array<SampleSlice, kSampleDeckSlices>, kSampleDeckSlots> sample_deck_slices{};

    // Frozen developmental topology. Empty for legacy presets.
    // Encoded offline; never parsed in the sample callback.
    std::string growth_snapshot{};

    PresetData();
    std::string serialize() const;
    bool deserialize(const std::string& data);

    // Deck chop-map side channel (same SD_MAP_<s>= grammar as serialize()).
    // Used by the VST3 state envelope, where 8x32 slice pairs cannot ride the
    // float parameter stream. apply_deck_maps is line-transactional like
    // deserialize: a malformed map rejects that slot's whole map, never a
    // partial silent slice set, and the parse uses fixed buffers only.
    std::string serialize_deck_maps() const;
    void apply_deck_maps(const char* text, size_t len);
};

class PresetManager {
public:
    PresetManager();
    const PresetData& get_current() const { return current_; }
    void set_macro(MacroId id, float val);
    float get_macro(MacroId id) const;

    void load_init_preset();
    void load_preset(const PresetData& preset);
    void set_preset_name(const std::string& name);

    static PresetData create_factory_lead();
    static PresetData create_factory_bass();
    static PresetData create_factory_stateful_bell();
    static PresetData create_factory_vocal_resonator();
    static PresetData create_factory_guitar_processor();
    static PresetData create_monolith();
    static PresetData create_feral_wobble();
    static PresetData create_velvet_lead();
    static PresetData create_sound_space();
    static PresetData create_tube_foundry();
    static PresetData create_clockwork_sub();
    static PresetData create_glass_chamber();

    PresetData& mutable_current() { return current_; }

private:
    PresetData current_;
};

} // namespace monkeys_ear
