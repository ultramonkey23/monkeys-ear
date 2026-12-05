#pragma once

#include "monkeys_ear/types.h"
#include "monkeys_ear/voice.h"
#include "monkeys_ear/filter.h"
#include "monkeys_ear/drive_tube.h"
#include "monkeys_ear/tube_rack.h"
#include "monkeys_ear/resonator_cab.h"
#include "monkeys_ear/delay.h"
#include "monkeys_ear/fdn_reverb.h"
#include "monkeys_ear/audio_input.h"
#include "monkeys_ear/safety_limiter.h"
#include "monkeys_ear/latency_meter.h"
#include "monkeys_ear/preset.h"
#include "monkeys_ear/preset_growth.h"
#include "monkeys_ear/growth_resonator.h"
#include "monkeys_ear/chrono_state.h"
#include "monkeys_ear/lfo.h"
#include "monkeys_ear/performance_field.h"
#include "monkeys_ear/tonal.h"
#include "monkeys_ear/onion_skin_eq.h"
#include "monkeys_ear/ecosystem_bus.h"
#include "monkeys_ear/pattern_sequencer.h"
#include "monkeys_ear/sample_deck.h"

namespace monkeys_ear {

class MonkeysEarEngine {
public:
    MonkeysEarEngine();
    ~MonkeysEarEngine() = default;

    // Initialization & lifecycle
    void init(float sample_rate, size_t max_block_size);
    void reset();

    // Real-time Audio Callback (CALLED ON AUDIO THREAD - ZERO ALLOC / LOCK FREE)
    void process_block(
        const float* input_l,
        const float* input_r,
        float* output_l,
        float* output_r,
        size_t num_samples
    );

    // MIDI Event Input (CALLED ON AUDIO THREAD)
    void handle_midi_note_on(int note,float velocity,int channel=0,int note_id=-1);
    void handle_midi_note_off(int note,int channel=-1,int note_id=-1);
    void handle_midi_poly_pressure(int note,int channel,int note_id,float pressure);
    void handle_midi_pitch_bend(float semitones);
    void handle_midi_cc(int cc_number, float value_0_to_1);
    void handle_all_notes_off();

    // Macro & Parameter Control
    void set_macro(MacroId id, float value);
    float get_macro(MacroId id) const;
    void load_preset(const PresetData& preset);
    // Non-audio-thread operation: develop and load a descendant of the current preset.
    // Returns its full lineage for inspection or external persistence.
    // Pure candidate authoring: never replaces the sound being played.
    GrownPreset preview_growth_candidate(std::uint32_t seed, unsigned steps = 512,
                                         float pressure = 0.6f) const;
    GrowthLineage grow_current_preset(std::uint32_t seed, unsigned steps = 512,
                                     float pressure = 0.6f);
    // Explicit evolutionary exploration workflow (keeper remains intact during A/B & audition)
    bool audition_growth_candidate(std::uint32_t seed, unsigned steps = 512,
                                   float pressure = 0.6f);
    bool set_growth_compare_keeper(bool play_keeper);
    GrowthLineage commit_auditioned_growth();
    GrowthLineage branch_growth_descendant(std::uint32_t seed, unsigned steps = 512,
                                           float pressure = 0.6f);
    void clear_growth_lineage();
    bool is_auditioning_growth() const { return auditioning_growth_; }
    bool is_comparing_keeper() const { return compare_playing_keeper_; }
    const PresetData& get_keeper_preset() const { return keeper_preset_; }
    GrowthLineage get_active_lineage() const;
    bool is_growth_resonator_active() const { return growth_resonator_.enabled(); }
    void apply_growth_lineage_rt(const GrowthLineage& lineage, bool enable) noexcept;
    const PresetData& get_current_preset() const;
    int get_sequencer_step() const { return pattern_sequencer_.current_step(); }

    // Wave 3 sample loading / capture playback deck. Mutations follow the
    // sample_deck.h thread contract (managed thread for load/settings).
    SampleDeck& sample_deck() noexcept { return sample_deck_; }
    const SampleDeck& sample_deck() const noexcept { return sample_deck_; }
    void set_sample_deck_settings(const SampleDeckSettings& settings);
    // Deck chop-map side channel (VST3 state restore / editor bridge). The
    // parse is fixed-buffer only, so this is safe from the audio thread when
    // a host snapshot is replayed there.
    void apply_sample_deck_maps(const char* text, size_t len);

    void set_master_gain_db(float db);
    void set_waveform(Waveform wf);
    void set_osc_fm(float fm);
    void set_osc2_semi(int semi);
    void set_osc_hard_sync(bool sync);
    void set_state_resistance(float r);
    void set_state_repulsion(float k);
    void set_state_coupling(float kappa);
    void set_state_persistence(float tau);
    void set_state_enabled(bool en);
    void set_lfo1_rate(float hz);
    void set_lfo1_depth(float depth);
    void set_input_route_mode(int mode);
    void set_parameter_normalized(int parameter_id, float value);
    void set_aftertouch(float value_0_to_1);
    // VST3 host transport is an optional source for the existing LFO clock.
    // Without a valid context, the recallable manual BPM remains authoritative.
    void set_host_transport(double tempo_bpm, bool tempo_valid,
                            double project_quarters, bool quarter_position_valid,
                            bool playing);
    float get_lfo_value() const { return lfo1_.get_current_value(); }

    // Latency & Real-time Metrics Query
    LatencyStats get_latency_stats() const;
    void reset_latency_stats() { latency_meter_.reset(); }
    float get_mic_rms() const { return audio_input_.get_rms_level(); }
    float get_mic_peak() const { return audio_input_.get_peak_level(); }
    size_t get_active_voices() const { return voice_manager_.active_voice_count(); }
    const ChronoStateVariables& get_chrono_state() const { return chrono_body_.get_state(); }
    const SoundSpaceMetrics& get_sound_space_metrics() const { return sound_space_.metrics(); }
    const OnionSkinMetrics& get_onion_metrics() const { return onion_eq_.metrics(); }
    bool is_eco_peer_active() const { return eco_peer_active_; }
    float get_eco_peer_pitch_cents() const { return eco_peer_pitch_cents_; }
    float get_eco_peer_confidence() const { return eco_peer_confidence_; }
    void sync_oscillator_morph_and_generator();

private:
    float sample_rate_;
    size_t max_block_size_;

    VoiceManager voice_manager_;
    AudioInputProcessor audio_input_;
    ChronoStateBody chrono_body_;
    LFO lfo1_;
    MultiPassFilter filter_;
    StateVariableFilter weight_lowpass_;
    ParametricEQ eq_;
    ExternalSubharmonic external_sub_;
    SoundSpaceProcessor sound_space_;
    GrowthResonator growth_resonator_;
    TubeDriveStage drive_tube_; // exact legacy path for older patches
    TubeRack tube_rack_;        // same filter -> cabinet insertion, no DSP fork
    CabinetResonator resonator_cab_;
    StereoDelay delay_;
    FDNReverb fdn_reverb_;
    SafetyLimiter safety_limiter_;
    LatencyMeter latency_meter_;
    PresetManager preset_manager_;

    float master_volume_;
    float host_tempo_bpm_=120.0f;
    bool host_tempo_valid_=false;
    float aftertouch_;
    float audio_envelope_;
    int current_midi_note_;
    float last_velocity_;
    float performance_drift_smoothed_=0.0f;
    float performance_fracture_smoothed_=0.0f;
    OnionSkinEQ onion_eq_;
    EcosystemBusClient eco_bus_;
    EnginePatternSequencer pattern_sequencer_{};
    SampleDeck sample_deck_{};
    int sample_note_seq_ = 0;
    PresetData keeper_preset_{};
    PresetData audition_preset_{};
    bool auditioning_growth_ = false;
    bool compare_playing_keeper_ = false;
    int last_eco_slot_ = 0;
    uint64_t eco_frame_counter_ = 0;
    bool eco_peer_active_ = false;
    float eco_peer_pitch_cents_ = 0.0f;
    float eco_peer_confidence_ = 0.0f;
    // Causal stereo DC blocking after the nonlinear chain and before limiting.
    float output_dc_coefficient_=0.f;
    float output_dc_x_[2]={},output_dc_y_[2]={};
    size_t modulation_counter_;
    MotionSmoother cutoff_motion_;
    MotionSmoother resonance_motion_;
    MotionSmoother fm_motion_;
    MotionSmoother sub_motion_;
    MotionSmoother drive_motion_;
    MotionSmoother master_gain_motion_; // shared stereo, zero-latency, audio-rate

    void apply_macros();
    void update_lfo_clock();
    void update_pattern_sequencer();
    void update_sample_deck();
    void apply_preset_direct(const PresetData& preset);
    void render_audio_span(const float* input_l, const float* input_r,
                           float* output_l, float* output_r,
                           size_t num_samples, float& block_energy_sq);
};

} // namespace monkeys_ear
