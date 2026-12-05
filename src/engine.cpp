#include "monkeys_ear/engine.h"
#include <cmath>
#include <bit>
#include <cstdint>

namespace monkeys_ear {

MonkeysEarEngine::MonkeysEarEngine()
    : sample_rate_(48000.0f),
      max_block_size_(512),
      master_volume_(0.85f), aftertouch_(0.0f), audio_envelope_(0.0f),
      current_midi_note_(60), last_velocity_(0.5f), modulation_counter_(0) {
    init(sample_rate_, max_block_size_);
}

void MonkeysEarEngine::init(float sample_rate, size_t max_block_size) {
    sample_rate_ = sample_rate > 0.0f ? sample_rate : 48000.0f;
    output_dc_coefficient_=std::exp(-TWO_PI*5.0f/sample_rate_);
    max_block_size_ = max_block_size > 0 ? max_block_size : 512;

    voice_manager_.set_sample_rate(sample_rate_);
    audio_input_.set_sample_rate(sample_rate_);
    chrono_body_.set_sample_rate(sample_rate_);
    lfo1_.set_sample_rate(sample_rate_);
    filter_.set_sample_rate(sample_rate_);
    weight_lowpass_.set_sample_rate(sample_rate_);
    eq_.set_sample_rate(sample_rate_);
    external_sub_.set_sample_rate(sample_rate_);
    sound_space_.set_sample_rate(sample_rate_);
    growth_resonator_.set_sample_rate(sample_rate_);
    // Host sample-rate changes must rebuild frequency-dependent coefficients.
    GrowthLineage sample_rate_graph{};
    if (GrowthSnapshotCodec::decode(preset_manager_.get_current().growth_snapshot,
                                    sample_rate_graph))
        growth_resonator_.compile(sample_rate_graph);
    else
        growth_resonator_.disable();
    onion_eq_.set_sample_rate(sample_rate_);
    pattern_sequencer_.prepare(sample_rate_);
    sample_deck_.prepare(sample_rate_);
    eco_bus_.ensure_connected();
    keeper_preset_ = preset_manager_.get_current();
    cutoff_motion_.set_sample_rate(sample_rate_, 7.0f);
    resonance_motion_.set_sample_rate(sample_rate_, 10.0f);
    fm_motion_.set_sample_rate(sample_rate_, 5.0f);
    sub_motion_.set_sample_rate(sample_rate_, 12.0f);
    drive_motion_.set_sample_rate(sample_rate_, 10.0f);
    master_gain_motion_.set_sample_rate(sample_rate_, 12.0f);
    drive_tube_.set_sample_rate(sample_rate_);
    tube_rack_.set_sample_rate(sample_rate_);
    resonator_cab_.set_sample_rate(sample_rate_);
    delay_.set_sample_rate(sample_rate_);
    fdn_reverb_.set_sample_rate(sample_rate_);
    latency_meter_.set_sample_rate(sample_rate_);
    latency_meter_.set_block_size(max_block_size_);

    reset();
    apply_macros();
    master_gain_motion_.reset(master_volume_); // no startup fade or preset drift
}

void MonkeysEarEngine::reset() {
    voice_manager_.all_sounds_off();
    audio_input_.reset();
    chrono_body_.reset();
    lfo1_.reset_phase();
    filter_.reset();
    weight_lowpass_.reset();
    eq_.reset();
    external_sub_.reset();
    sound_space_.reset();
    growth_resonator_.reset();
    onion_eq_.reset();
    pattern_sequencer_.reset(*this);
    sample_deck_.reset();
    eco_bus_.publish_inactive(last_eco_slot_, 0);
    eco_peer_active_ = false;
    eco_peer_pitch_cents_ = 0.0f;
    eco_peer_confidence_ = 0.0f;
    drive_tube_.reset();
    tube_rack_.reset();
    resonator_cab_.reset();
    delay_.reset();
    fdn_reverb_.reset();
    safety_limiter_.reset();
    output_dc_x_[0]=output_dc_x_[1]=output_dc_y_[0]=output_dc_y_[1]=0.f;
    latency_meter_.reset();
    master_gain_motion_.reset(master_volume_); // deactivation resets audible history
    performance_drift_smoothed_=field_unit(preset_manager_.get_current().performance_drift);
    performance_fracture_smoothed_=field_unit(preset_manager_.get_current().performance_fracture);
}

namespace {
// Quarter notes per LFO cycle, including triplet and dotted timing.
// This is tempo-independent and shared by manual/host clock selection.
constexpr float kBeatDivisions[12]={
    16.0f,8.0f,4.0f,2.0f,1.0f,0.5f,0.25f,0.125f,
    2.0f/3.0f,1.0f/3.0f,0.75f,0.375f
};
inline bool finite32(float value) {
    return (std::bit_cast<std::uint32_t>(value)&0x7f800000u)!=0x7f800000u;
}
inline bool finite64(double value) {
    return (std::bit_cast<std::uint64_t>(value)&0x7ff0000000000000ULL)
            !=0x7ff0000000000000ULL;
}
} // namespace

void MonkeysEarEngine::update_lfo_clock() {
    const auto& p=preset_manager_.get_current();
    const float tempo=(p.lfo_follow_host_tempo&&host_tempo_valid_)
        ? host_tempo_bpm_:p.tempo_bpm;
    const bool hosted=p.lfo_follow_host_tempo&&host_tempo_valid_;
    const float rate=p.lfo_tempo_sync
        ? clamp(tempo,hosted?20.0f:40.0f,hosted?400.0f:240.0f)/60.0f/kBeatDivisions[std::clamp(p.lfo_subdivision,0,11)]
        : p.lfo1_rate_hz;
    lfo1_.set_rate_hz(clamp(rate,0.05f,30.0f));
}

void MonkeysEarEngine::update_pattern_sequencer() {
    const auto& p = preset_manager_.get_current();
    const float tempo = (p.lfo_follow_host_tempo && host_tempo_valid_)
        ? host_tempo_bpm_ : p.tempo_bpm;
    PatternSequencerSettings seq{};
    seq.enabled = p.pattern_enabled;
    seq.pattern_index = p.pattern_index;
    seq.loop_steps = p.pattern_steps;
    seq.division = p.pattern_division;
    seq.quantize_strength = p.pattern_quantize;
    seq.swing = p.lfo_groove;
    seq.gate = p.pattern_gate;
    seq.transpose_semi = p.pattern_transpose;
    seq.bpm = static_cast<double>(tempo);
    seq.sample_rate = static_cast<double>(sample_rate_);
    pattern_sequencer_.configure(*this, seq);
}

void MonkeysEarEngine::update_sample_deck() {
    const auto& p = preset_manager_.get_current();
    SampleDeckSettings deck{};
    deck.enabled = p.sample_deck_enabled;
    // Routing flag stays engine-side (not recall state): preserve it.
    deck.trigger_from_midi = sample_deck_.settings().trigger_from_midi;
    deck.trigger_slot = p.sample_deck_trigger_slot;
    deck.base_note = p.sample_deck_base_note;
    deck.level = p.sample_deck_level;
    deck.attack_seconds = p.sample_deck_attack;
    deck.release_seconds = p.sample_deck_release;
    deck.one_shot = p.sample_deck_one_shot;
    deck.loop_slices = p.sample_deck_loop;
    sample_deck_.set_settings(deck);
    for (int slot = 0; slot < kSampleDeckSlots; ++slot) {
        const int count = p.sample_deck_slice_counts[static_cast<size_t>(slot)];
        sample_deck_.set_slices(slot,
            count > 0 ? p.sample_deck_slices[static_cast<size_t>(slot)].data() : nullptr,
            count);
    }
}

void MonkeysEarEngine::apply_sample_deck_maps(const char* text, size_t len) {
    preset_manager_.mutable_current().apply_deck_maps(text, len);
    update_sample_deck();
}

void MonkeysEarEngine::set_host_transport(double tempo, bool tempo_valid,
                                           double project_quarters,
                                           bool quarter_position_valid, bool playing) {
    const bool valid=tempo_valid&&finite64(tempo)&&tempo>=20.0&&tempo<=400.0;
    const float bpm=valid?static_cast<float>(tempo):120.0f;
    if(host_tempo_valid_!=valid || (valid&&host_tempo_bpm_!=bpm)) {
        host_tempo_valid_=valid;
        host_tempo_bpm_=bpm;
        update_lfo_clock();
        update_pattern_sequencer();
    }
    const auto& p=preset_manager_.get_current();
    if(playing&&p.lfo_tempo_sync&&p.lfo_follow_host_tempo
       &&quarter_position_valid&&finite64(project_quarters)) {
        const double beats=kBeatDivisions[std::clamp(p.lfo_subdivision,0,11)];
        const double phase=std::fmod(project_quarters/beats,1.0);
        lfo1_.reset_phase(static_cast<float>(phase));
    }
    if (p.pattern_enabled && p.lfo_follow_host_tempo) {
        pattern_sequencer_.sync_to_host_quarters(project_quarters, quarter_position_valid, playing);
    }
}

void MonkeysEarEngine::apply_macros() {
    const PresetData& p = preset_manager_.get_current();

    // Macro 1: Brightness / Filter Cutoff (exponential map 40Hz to 18000Hz)
    float m_cutoff = p.macros[MACRO_CUTOFF];
    float cutoff_hz = 40.0f * std::pow(450.0f, m_cutoff);
    float key_ratio = std::pow(2.0f, p.filter_key_tracking * (static_cast<float>(current_midi_note_)-60.0f)/12.0f);
    cutoff_hz = clamp(cutoff_hz * key_ratio, 20.0f, sample_rate_*0.45f);

    // Macro 2: Bite / Filter Resonance (0.05 to 0.92)
    float m_res = p.macros[MACRO_RESONANCE];
    float resonance_a = 0.05f + m_res * 0.85f;
    filter_.set_stage(0, static_cast<FilterMode>(clamp(p.filter_mode_a,0,4)), cutoff_hz,
                      resonance_a, p.filter_drive, p.filter_slope_a_24db);
    filter_.set_stage(1, static_cast<FilterMode>(clamp(p.filter_mode_b,0,4)), p.filter_cutoff_b_hz,
                      p.filter_resonance_b, p.filter_drive, p.filter_slope_b_24db);
    filter_.set_routing(static_cast<FilterRouting>(clamp(p.filter_routing,0,2)));
    filter_.set_mix(p.filter_wet);
    weight_lowpass_.set_mode(FilterMode::Lowpass);
    weight_lowpass_.set_cutoff(clamp(std::min(180.0f, cutoff_hz), 55.0f, 180.0f));
    weight_lowpass_.set_resonance(0.05f);

    // Macro 3: Heat / Tube Saturation (0.0 to 1.0)
    float m_drive = p.macros[MACRO_DRIVE];
    drive_tube_.set_drive(m_drive);
    drive_tube_.set_mix(0.2f + m_drive * 0.8f);
    tube_rack_.set_controls(p.tube_rack);

    // Macro 4: Body / Cabinet Resonance
    float m_body = p.macros[MACRO_BODY];
    resonator_cab_.set_body_size(0.6f + m_body * 1.4f);
    resonator_cab_.set_resonance(0.1f + m_body * 0.7f);
    resonator_cab_.set_mix(m_body * 0.75f);

    // Macro 5: Delay (time 120ms to 650ms, mix 0.0 to 0.65)
    float m_delay = p.macros[MACRO_DELAY];
    delay_.set_time_left(0.15f + m_delay * 0.35f);
    delay_.set_time_right(0.22f + m_delay * 0.48f);
    delay_.set_feedback(0.20f + m_delay * 0.55f);
    delay_.set_mix(m_delay * 0.65f);

    // Macro 6: Space / FDN Reverb Depth & Decay
    float m_space = p.macros[MACRO_SPACE];
    fdn_reverb_.set_room_size(0.6f + m_space * 1.4f);
    fdn_reverb_.set_decay_time(0.5f + m_space * 6.0f);
    fdn_reverb_.set_mix(m_space * 0.70f);

    // Macro 7: Mic Blend (0.0 = pure synth, 1.0 = pure mic)
    float m_mic = p.macros[MACRO_MIC_BLEND];
    audio_input_.set_mix(m_mic);
    audio_input_.set_vocal_controls(p.vocal_expression);

    // Macro 8: Dynamic Character / Cathode Sag
    float m_char = p.macros[MACRO_CHARACTER];
    drive_tube_.set_memory_sag(m_char);
    tube_rack_.set_character(m_char);

    // Master volume from preset
    master_volume_ = std::pow(10.0f, p.master_gain_db / 20.0f) * 0.85f;

    // Advanced Sound Construction: Oscillators
    voice_manager_.set_waveform(static_cast<Waveform>(p.synth_waveform));
    voice_manager_.set_sub_mix(p.sub_mix);
    voice_manager_.set_fundamental_mix(p.fundamental_mix);
    voice_manager_.set_sub_ratio(p.sub_ratio_denominator);
    voice_manager_.set_sub_phase(p.sub_phase);
    voice_manager_.set_sub_polarity(p.sub_polarity_inverted);
    voice_manager_.set_sub_saturation(p.sub_saturation);
    voice_manager_.set_sub_envelope(p.sub_envelope_amount);
    voice_manager_.set_noise_mix(p.noise_mix);
    voice_manager_.set_fm_amount(p.osc_fm_amount);
    voice_manager_.set_osc2_semi(p.osc2_semi);
    voice_manager_.set_hard_sync(p.osc_hard_sync);
    voice_manager_.set_amp_envelope(p.amp_attack, p.amp_decay, p.amp_sustain, p.amp_release);
    voice_manager_.set_filter_envelope(p.filter_attack, p.filter_decay, p.filter_sustain, p.filter_release);
    voice_manager_.set_voice_mode(p.mono_mode, p.legato);
    voice_manager_.set_portamento(p.portamento_seconds);

    // Cody's Chrono-Stateful Resonant Body
    chrono_body_.set_resistance(p.state_resistance);
    chrono_body_.set_repulsion(p.state_repulsion);
    chrono_body_.set_coupling(p.state_coupling);
    chrono_body_.set_memory_persistence(p.state_persistence);
    chrono_body_.set_enabled(p.state_enabled);
    chrono_body_.set_frequency(cutoff_hz * 0.75f); // Modal body tuned relative to cutoff
    chrono_body_.set_mix(0.60f);

    // Retain one LFO and its original modulation destinations. Groove is
    // a phase warp, not an additional modulation graph.
    update_lfo_clock();
    lfo1_.set_swing(p.lfo_groove);
    lfo1_.set_depth(p.lfo1_depth);
    lfo1_.set_waveform(static_cast<LFOWaveform>(clamp(p.lfo1_waveform,0,4)));
    external_sub_.set_ratio(p.sub_ratio_denominator);
    external_sub_.set_phase(p.sub_phase);
    external_sub_.set_polarity(p.sub_polarity_inverted);
    external_sub_.set_saturation(p.sub_saturation);
    for (size_t i=0;i<ParametricEQ::NUM_BANDS;++i) {
        eq_.set_band(i, {static_cast<EQType>(clamp(p.eq_type[i],0,5)), p.eq_frequency_hz[i], p.eq_gain_db[i], p.eq_q[i]});
    }
    eq_.set_bypass(p.eq_bypass);
    eq_.set_gain_compensation(p.eq_gain_compensation);
    sound_space_.set_controls(p.sound_space);
    sync_oscillator_morph_and_generator();
    update_pattern_sequencer();
    update_sample_deck();
}

void MonkeysEarEngine::set_macro(MacroId id, float value) {
    preset_manager_.set_macro(id, value);
    apply_macros();
}

float MonkeysEarEngine::get_macro(MacroId id) const {
    return preset_manager_.get_macro(id);
}

void MonkeysEarEngine::apply_preset_direct(const PresetData& preset) {
    preset_manager_.load_preset(preset);
    // Frozen graph is recalled through the same native preset load pathway.
    // Legacy and invalid snapshots retain the exact disabled signal path.
    GrowthLineage recalled{};
    if (GrowthSnapshotCodec::decode(preset.growth_snapshot, recalled))
        growth_resonator_.compile(recalled);
    else
        growth_resonator_.disable();
    apply_macros();
}

void MonkeysEarEngine::load_preset(const PresetData& preset) {
    keeper_preset_ = preset;
    audition_preset_ = preset;
    auditioning_growth_ = false;
    compare_playing_keeper_ = false;
    apply_preset_direct(preset);
}

GrownPreset MonkeysEarEngine::preview_growth_candidate(std::uint32_t seed,
                                                       unsigned steps, float pressure) const {
    return PresetGrowth::develop(preset_manager_.get_current(), seed, steps, pressure);
}

GrowthLineage MonkeysEarEngine::grow_current_preset(std::uint32_t seed,
                                                       unsigned steps, float pressure) {
    // A no-op must not reload the patch or reset active resonator history.
    if (steps == 0u || !finite32(pressure) || pressure <= 0.0f) {
        GrowthLineage existing{};
        GrowthSnapshotCodec::decode(preset_manager_.get_current().growth_snapshot, existing);
        return existing;
    }
    // Offline/control-thread operation: preset loading reconfigures DSP state.
    const auto grown = preview_growth_candidate(seed, steps, pressure);
    load_preset(grown.preset);
    return grown.lineage;
}

bool MonkeysEarEngine::audition_growth_candidate(std::uint32_t seed, unsigned steps, float pressure) {
    if (steps == 0u || !finite32(pressure) || pressure <= 0.0f) return false;
    if (!auditioning_growth_) {
        keeper_preset_ = preset_manager_.get_current();
    }
    const auto grown = PresetGrowth::develop(keeper_preset_, seed, steps, pressure);
    audition_preset_ = grown.preset;
    auditioning_growth_ = true;
    compare_playing_keeper_ = false;
    apply_preset_direct(audition_preset_);
    return grown.lineage.branches > 0 || !audition_preset_.growth_snapshot.empty();
}

bool MonkeysEarEngine::set_growth_compare_keeper(bool play_keeper) {
    if (!auditioning_growth_) return false;
    compare_playing_keeper_ = play_keeper;
    apply_preset_direct(compare_playing_keeper_ ? keeper_preset_ : audition_preset_);
    return true;
}

GrowthLineage MonkeysEarEngine::commit_auditioned_growth() {
    if (auditioning_growth_) {
        keeper_preset_ = audition_preset_;
        auditioning_growth_ = false;
        compare_playing_keeper_ = false;
        apply_preset_direct(keeper_preset_);
    } else {
        keeper_preset_ = preset_manager_.get_current();
    }
    return get_active_lineage();
}

GrowthLineage MonkeysEarEngine::branch_growth_descendant(std::uint32_t seed, unsigned steps, float pressure) {
    if (auditioning_growth_ && !compare_playing_keeper_) {
        commit_auditioned_growth();
    } else if (auditioning_growth_ && compare_playing_keeper_) {
        auditioning_growth_ = false;
        compare_playing_keeper_ = false;
        apply_preset_direct(keeper_preset_);
    }
    return grow_current_preset(seed, steps, pressure);
}

void MonkeysEarEngine::clear_growth_lineage() {
    auditioning_growth_ = false;
    compare_playing_keeper_ = false;
    keeper_preset_ = preset_manager_.get_current();
    keeper_preset_.growth_snapshot.clear();
    apply_preset_direct(keeper_preset_);
}

GrowthLineage MonkeysEarEngine::get_active_lineage() const {
    GrowthLineage g{};
    GrowthSnapshotCodec::decode(preset_manager_.get_current().growth_snapshot, g);
    return g;
}

void MonkeysEarEngine::apply_growth_lineage_rt(const GrowthLineage& lineage, bool enable) noexcept {
    if (enable && lineage.node_count > 0) {
        growth_resonator_.compile(lineage);
    } else {
        growth_resonator_.disable();
    }
}

const PresetData& MonkeysEarEngine::get_current_preset() const {
    return preset_manager_.get_current();
}

void MonkeysEarEngine::set_master_gain_db(float db) {
    preset_manager_.mutable_current().master_gain_db = clamp(db, -100.0f, 12.0f); apply_macros();
}

void MonkeysEarEngine::set_waveform(Waveform wf) {
    preset_manager_.mutable_current().synth_waveform = static_cast<int>(wf); apply_macros();
}

void MonkeysEarEngine::set_osc_fm(float fm) {
    preset_manager_.mutable_current().osc_fm_amount = clamp(fm,0.0f,1.0f); apply_macros();
}

void MonkeysEarEngine::set_osc2_semi(int semi) {
    preset_manager_.mutable_current().osc2_semi = clamp(semi,-24,24); apply_macros();
}

void MonkeysEarEngine::set_osc_hard_sync(bool sync) {
    preset_manager_.mutable_current().osc_hard_sync = sync; apply_macros();
}

void MonkeysEarEngine::set_state_resistance(float r) {
    preset_manager_.mutable_current().state_resistance = clamp(r,0.0f,1.0f); apply_macros();
}

void MonkeysEarEngine::set_state_repulsion(float k) {
    preset_manager_.mutable_current().state_repulsion = clamp(k,0.0f,1.0f); apply_macros();
}

void MonkeysEarEngine::set_state_coupling(float kappa) {
    preset_manager_.mutable_current().state_coupling = clamp(kappa,0.0f,1.0f); apply_macros();
}

void MonkeysEarEngine::set_state_persistence(float tau) {
    preset_manager_.mutable_current().state_persistence = clamp(tau,0.0f,1.0f); apply_macros();
}

void MonkeysEarEngine::set_state_enabled(bool en) {
    preset_manager_.mutable_current().state_enabled = en; apply_macros();
}

void MonkeysEarEngine::set_lfo1_rate(float hz) {
    preset_manager_.mutable_current().lfo1_rate_hz = clamp(hz,0.05f,30.0f); apply_macros();
}

void MonkeysEarEngine::set_lfo1_depth(float depth) {
    preset_manager_.mutable_current().lfo1_depth = clamp(depth,0.0f,1.0f); apply_macros();
}

void MonkeysEarEngine::set_input_route_mode(int mode) {
    preset_manager_.mutable_current().input_route_mode = clamp(mode,0,2); apply_macros();
}

void MonkeysEarEngine::set_aftertouch(float value) {
    if (!finite32(value)) return;
    aftertouch_ = clamp(value,0.0f,1.0f);
    growth_resonator_.set_expression(aftertouch_);
}

void MonkeysEarEngine::sync_oscillator_morph_and_generator() {
    const PresetData& p = preset_manager_.get_current();
    const int eff_a = (p.wave_a_family == 0)
        ? std::max(0, std::min(3, p.synth_waveform))
        : std::max(4, std::min(kWaveFamilyCount - 1, p.wave_a_family + 3));
    const int eff_b = std::max(0, std::min(kWaveFamilyCount - 1, p.wave_b));
    WaveformGeneratorParams gen{
        p.gen_shape, p.gen_odd_even, p.gen_tilt, p.gen_formant,
        p.phase_warp, p.wave_fold, p.morph_curve, p.gen_harmonics
    };
    voice_manager_.set_generator_params(gen);
    voice_manager_.set_wave_morph_controls(
        eff_a, eff_b, p.wave_morph, p.phase_warp, p.wave_fold,
        clamp(p.osc_unison, 1, 5), p.unison_detune_cents,
        p.sub_harmonics, p.env_to_morph);
    voice_manager_.set_deep_osc_controls(
        p.osc2_wave, p.osc2_fine_cents, p.ring_mod_mix,
        p.unison_width, p.analog_drift, p.auto_morph_rate,
        p.morph_curve, p.osc_balance);
    OnionSkinControls osc_ctrl{};
    osc_ctrl.enabled = p.onion_enabled;
    osc_ctrl.intent = static_cast<OnionSkinIntent>(clamp(p.onion_intent, 0, 2));
    osc_ctrl.amount = p.onion_amount;
    osc_ctrl.sensitivity = p.onion_sensitivity;
    osc_ctrl.low_protect = p.onion_low_protect;
    osc_ctrl.transient_protect = p.onion_transient_protect;
    osc_ctrl.harmonic_protect = p.onion_harmonic_protect;
    osc_ctrl.tilt_db = p.onion_tilt_db;
    osc_ctrl.q_focus = p.onion_q_focus;
    osc_ctrl.air_db = p.onion_air_db;
    osc_ctrl.manual_db = p.onion_band_db;
    onion_eq_.set_controls(osc_ctrl);
    const int safe_slot = clamp(p.eco_slot, 0, static_cast<int>(EcosystemBusClient::kSlotCount) - 1);
    if (safe_slot != last_eco_slot_ || (p.eco_mode != 1 && p.eco_mode != 3)) {
        eco_bus_.publish_inactive(last_eco_slot_, 0);
    }
    last_eco_slot_ = safe_slot;
}

void MonkeysEarEngine::set_parameter_normalized(int id, float v) {
    // The product is compiled with fast-math: use IEEE exponent bits, not
    // std::isfinite(), to reject hostile VST3 values before clamping.
    if((std::bit_cast<std::uint32_t>(v)&0x7f800000u)==0x7f800000u||id<0)return;
    v=clamp(v,0.0f,1.0f); auto& p=preset_manager_.mutable_current();
    if(id==172){handle_midi_cc(64,v);return;} // mapped CC64; performance state, not a preset field
    if(id<NUM_MACROS){ preset_manager_.set_macro(static_cast<MacroId>(id),v); apply_macros(); return; }
    if(id>=kTubeRackParamBase&&id<kTubeRackParamBase+kTubeRackParamCount){
        const int f=id-kTubeRackParamBase;
        if(f<kTubeRackGlobalParams){
            if(f==0)p.tube_rack.enabled=v>=0.5f;
            else if(f==1)p.tube_rack.parallel=v>=0.5f;
            else if(f==2)p.tube_rack.shared_supply=v;
            else if(f==3)p.tube_rack.output=v;
            else p.tube_rack.antialias=v>=0.5f;
        }else{
            int slot=(f-kTubeRackGlobalParams)/kTubeRackSlotParams;
            int field=(f-kTubeRackGlobalParams)%kTubeRackSlotParams;
            auto& t=p.tube_rack.slots[static_cast<size_t>(slot)];
            switch(field){
              case 0:t.enabled=v>=0.5f;break;
              case 1:t.flavor=std::min(kTubeFlavorCount-1,static_cast<int>(v*kTubeFlavorCount));break;
              case 2:t.drive=v;break;
              case 3:t.bias=v*2.0f-1.0f;break;
              case 4:t.plate_load=v;break;
              case 5:t.sag=v;break;
              case 6:t.coupling=v;break;
              case 7:t.mix=v;break;
            }
        }
        apply_macros();return;
    }
    // Existing ADSR is the sole voice envelope implementation. These IDs
    // expose its controls to hosts without changing its signal path.
    if(id>=161&&id<=168){
        float seconds=0.001f+v*v*6.0f;
        switch(id){
          case 161:p.amp_attack=seconds;break;
          case 162:p.amp_decay=seconds;break;
          case 163:p.amp_sustain=v;break;
          case 164:p.amp_release=seconds;break;
          case 165:p.filter_attack=seconds;break;
          case 166:p.filter_decay=seconds;break;
          case 167:p.filter_sustain=v;break;
          case 168:p.filter_release=seconds;break;
        }
        apply_macros();return;
    }
    if(id>=169&&id<=171){
        if(id==169)p.lfo_tempo_sync=v>=0.5f;
        else if(id==170)p.tempo_bpm=40.0f+200.0f*v;
        else p.lfo_subdivision=std::min(11,static_cast<int>(v*12.0f));
        apply_macros();return;
    }
    if(id==174||id==175){
        if(id==174)p.lfo_follow_host_tempo=v>=0.5f;
        else p.lfo_groove=v;
        apply_macros();return;
    }
    if(id==176||id==177){
        if(id==176)p.performance_drift=v;
        else p.performance_fracture=v;
        // The audio callback smooths both axes; no heavyweight DSP reset.
        return;
    }
    if (id >= 245 && id <= 258) {
        switch (id) {
            case 245: {
                const int root_idx = std::clamp(static_cast<int>(std::lround(v * 11.0f)), 0, 11);
                p.vocal_expression.target.tuning.root_cents = static_cast<float>((root_idx + 3) % 12) * 100.0f;
                apply_macros();
                return;
            }
            case 246: {
                const int tidx = std::clamp(static_cast<int>(std::lround(v * 29.0f)), 0, 29);
                const float keep_root = p.vocal_expression.target.tuning.root_cents;
                p.vocal_expression.target.tuning.set_builtin(static_cast<VocalBuiltinTuning>(tidx));
                p.vocal_expression.target.tuning.root_cents = keep_root;
                apply_macros();
                return;
            }
            case 247: p.vocal_expression.target.articulation = v * 2.0f - 1.0f; apply_macros(); return;
            case 248: p.vocal_expression.target.portamento = v; apply_macros(); return;
            case 249: p.vocal_expression.target.target_hysteresis = v; apply_macros(); return;
            case 250: p.vocal_expression.target.onset_protection = v; apply_macros(); return;
            case 251: p.onion_harmonic_protect = v; sync_oscillator_morph_and_generator(); return;
            case 252: p.pattern_enabled = v >= 0.5f; update_pattern_sequencer(); return;
            case 253: p.pattern_index = std::clamp(static_cast<int>(std::lround(v * 7.0f)), 0, 7); update_pattern_sequencer(); return;
            case 254: p.pattern_steps = 1 + std::clamp(static_cast<int>(std::lround(v * 31.0f)), 0, 31); update_pattern_sequencer(); return;
            case 255: p.pattern_division = std::clamp(static_cast<int>(std::lround(v * 5.0f)), 0, 5); update_pattern_sequencer(); return;
            case 256: p.pattern_quantize = v; update_pattern_sequencer(); return;
            case 257: p.pattern_gate = 0.10f + v * 0.90f; update_pattern_sequencer(); return;
            case 258: p.pattern_transpose = std::clamp(static_cast<int>(std::lround((v - 0.5f) * 24.0f)), -12, 12); update_pattern_sequencer(); return;
            case 259: p.sample_deck_enabled = v >= 0.5f; update_sample_deck(); return;
            case 260: p.sample_deck_trigger_slot = std::clamp(static_cast<int>(std::lround(v * 7.0f)), 0, 7); update_sample_deck(); return;
            case 261: p.sample_deck_base_note = std::clamp(static_cast<int>(std::lround(v * 127.0f)), 0, 127); update_sample_deck(); return;
            case 262: p.sample_deck_level = clamp(v, 0.0f, 1.0f) * 2.0f; update_sample_deck(); return;
            case 263: { const float t = clamp(v, 0.0f, 1.0f); p.sample_deck_attack = t * t * 0.1f; update_sample_deck(); return; }
            case 264: { const float t = clamp(v, 0.0f, 1.0f); p.sample_deck_release = t * t * 0.5f; update_sample_deck(); return; }
            case 265: p.sample_deck_one_shot = v >= 0.5f; update_sample_deck(); return;
            case 266: p.sample_deck_loop = v >= 0.5f; update_sample_deck(); return;
            default: return;
        }
    }
    if(id>=178&&id<=244){
        switch(id){
            case 178: p.wave_a_family=std::min(5,static_cast<int>(v*6.0f)); break;
            case 179: p.wave_b=std::min(8,static_cast<int>(v*9.0f)); break;
            case 180: p.wave_morph=v; break;
            case 181: p.phase_warp=v; break;
            case 182: p.wave_fold=v; break;
            case 183: p.osc_unison=1+std::min(4,static_cast<int>(v*5.0f)); break;
            case 184: p.unison_detune_cents=v*50.0f; break;
            case 185: p.sub_harmonics=v; break;
            case 186: p.env_to_morph=(v*2.0f)-1.0f; break;
            case 187: p.lfo_to_morph=v; break;
            case 188: p.gen_shape=v; break;
            case 189: p.gen_odd_even=v; break;
            case 190: p.gen_tilt=v; break;
            case 191: p.gen_formant=v; break;
            case 192: p.onion_enabled=v>=0.5f; break;
            case 193: p.onion_intent=std::min(2,static_cast<int>(v*3.0f)); break;
            case 194: p.onion_amount=v; break;
            case 195: p.onion_sensitivity=v; break;
            case 196: p.onion_low_protect=v; break;
            case 197: p.onion_transient_protect=v; break;
            case 198: p.eco_mode=std::min(3,static_cast<int>(v*4.0f)); break;
            case 199: p.eco_slot=std::min(7,static_cast<int>(v*8.0f)); break;
            case 200: p.eco_peer_weight=v; break;
            case 201: p.eco_pitch_follow=v; break;
            case 202: p.osc2_wave=std::min(9,static_cast<int>(v*10.0f)); break;
            case 203: p.osc2_fine_cents=(v-0.5f)*100.0f; break;
            case 204: p.ring_mod_mix=v; break;
            case 205: p.unison_width=v; break;
            case 206: p.analog_drift=v; break;
            case 207: case 208: case 209: case 210:
            case 211: case 212: case 213: case 214:
                p.gen_harmonics[static_cast<size_t>(id-207)]=v; break;
            case 215: p.auto_morph_rate=v*8.0f; break;
            case 216: p.morph_curve=std::min(3,static_cast<int>(v*4.0f)); break;
            case 217: p.osc_balance=v; break;
            case 218: p.onion_tilt_db=(v-0.5f)*12.0f; break;
            case 219: p.onion_q_focus=0.85f+v*(4.5f-0.85f); break;
            case 220: p.onion_air_db=(v-0.5f)*12.0f; break;
            default:
                if (id >= 221 && id <= 244) {
                    p.onion_band_db[static_cast<size_t>(id - 221)] = (v - 0.5f) * 24.0f;
                }
                break;
        }
        sync_oscillator_morph_and_generator();
        return;
    }
    switch(id){
      case 8:p.master_gain_db=v>0.001f?(v-0.85f)*40.0f:-100.0f;break; case 9:p.synth_waveform=static_cast<int>(v*3.99f);break;
      case 10:p.osc_fm_amount=v;break; case 11:p.osc2_semi=static_cast<int>(std::round((v-.5f)*48));break; case 12:p.osc_hard_sync=v>=.5f;break;
      case 13:p.state_resistance=v;break;case 14:p.state_repulsion=v;break;case 15:p.state_coupling=v;break;case 16:p.state_persistence=v;break;case 17:p.state_enabled=v>=.5f;break;case 18:p.input_route_mode=static_cast<int>(v*2.99f);break;
      case 19:p.fundamental_mix=v;break;case 20:p.sub_mix=v;break;case 21:p.sub_ratio_denominator=1+static_cast<int>(v*3.99f);break;case 22:p.sub_phase=v;break;case 23:p.sub_polarity_inverted=v>=.5f;break;case 24:p.sub_saturation=v;break;case 25:p.sub_envelope_amount=v;break;case 26:p.source_level=v;break;case 27:p.character_level=v;break;
      case 28:p.filter_mode_a=static_cast<int>(v*4.99f);break;case 29:p.filter_cutoff_b_hz=40.0f*std::pow(450.0f,v);break;case 30:p.filter_mode_b=static_cast<int>(v*4.99f);break;case 31:p.filter_routing=static_cast<int>(v*2.99f);break;case 32:p.filter_wet=v;break;case 33:p.filter_key_tracking=v;break;case 34:p.filter_slope_a_24db=v>=.5f;break;case 35:p.filter_slope_b_24db=v>=.5f;break;case 36:p.filter_drive=v*2.0f;break;
      case 53:p.eq_bypass=v>=.5f;break;case 54:p.eq_gain_compensation=v>=.5f;break;case 55:p.lfo1_rate_hz=.05f*std::pow(600.0f,v);break;case 56:p.lfo1_waveform=static_cast<int>(v*4.99f);break;case 57:p.motion_curve=v;break;case 58:p.mod_lfo_cutoff=(v-.5f)*2;break;case 59:p.mod_lfo_resonance=(v-.5f)*2;break;case 60:p.mod_lfo_fm=(v-.5f)*2;break;case 61:p.mod_lfo_sub_blend=(v-.5f)*2;break;case 62:p.mod_lfo_drive=(v-.5f)*2;break;case 63:p.mod_lfo_eq_frequency=(v-.5f)*2;break;case 64:p.mod_lfo_eq_gain=(v-.5f)*2;break;case 65:p.mod_state_direction_filter=(v-.5f)*2;break;case 66:p.mod_state_fast_fm=(v-.5f)*2;break;case 67:p.mod_state_slow_balance=(v-.5f)*2;break;case 68:p.mod_state_slow_resonator=(v-.5f)*2;break;case 69:p.mod_audio_envelope_drive=(v-.5f)*2;break;
      case 70:p.mono_mode=v>=.5f;break;case 71:p.legato=v>=.5f;break;case 72:p.portamento_seconds=v*v*2.0f;break;case 73:p.pitch_bend_range=1.0f+v*23.0f;break;case 74:p.vibrato_depth_semitones=v*2.0f;break;case 75:p.velocity_tone=v;break;case 76:p.aftertouch_filter=(v-.5f)*2;break;case 77:p.aftertouch_drive=(v-.5f)*2;break;case 78:p.lfo1_depth=v;break;
      case 79:{ // preserve every pre-existing normalized factory selector value
          const int patch=std::min(3,static_cast<int>(v*3.99f));
          if(patch==1)load_preset(PresetManager::create_monolith());
          else if(patch==2)load_preset(PresetManager::create_feral_wobble());
          else if(patch==3)load_preset(PresetManager::create_velvet_lead());
          return;
      }
      case 173:{ // new selector; old ID 79 is never repurposed
          const int patch=std::min(7,static_cast<int>(v*8.0f));
          if(patch==1)load_preset(PresetManager::create_monolith());
          else if(patch==2)load_preset(PresetManager::create_feral_wobble());
          else if(patch==3)load_preset(PresetManager::create_velvet_lead());
          else if(patch==4)load_preset(PresetManager::create_tube_foundry());
          else if(patch==5)load_preset(PresetManager::create_clockwork_sub());
          else if(patch==6)load_preset(PresetManager::create_glass_chamber());
          else if(patch==7)load_preset(PresetManager::create_sound_space());
          return;
      }
      case 80:handle_midi_pitch_bend((v-.5f)*2.0f*p.pitch_bend_range);return;
      case 81:set_aftertouch(v);return;
      case 82:p.sound_space.enabled=v>=.5f;break;
      case 83:p.sound_space.pitch_bound_cents=v*100.0f;break;
      case 84:p.sound_space.harmonic_bound_cents=v*100.0f;break;
      case 85:p.sound_space.modal_bound_cents=v*100.0f;break;
      case 86:p.sound_space.movement_hz=.02f*std::pow(1000.0f,v);break;
      case 87:p.sound_space.attraction=v;break;case 88:p.sound_space.resistance=v;break;case 89:p.sound_space.repulsion=v;break;
      case 90:p.sound_space.frequency_freedom=v;break;case 91:p.sound_space.energy_widen=(v-.5f)*2.0f;break;
      case 92:p.sound_space.attack_freedom=v;break;case 93:p.sound_space.release_relaxation=v;break;
      case 94:p.sound_space.pitch_mix=v;break;case 95:p.sound_space.harmonic_mix=v;break;case 96:p.sound_space.modal_mix=v;break;
      case 97:p.sound_space.spectral_depth_db=v*18.0f;break;case 98:p.sound_space.spectral_priority=v;break;
      case 99:p.sound_space.phase_offset_cycles=(v-.5f)*.5f;break;case 100:p.sound_space.phase_coupling=v;break;
      case 113:p.vocal_expression.enabled=v>=.5f;break;case 114:p.vocal_expression.correction_strength=v;break;case 115:p.vocal_expression.drift_retention=v;break;case 116:p.vocal_expression.vibrato_retention=v;break;case 117:p.vocal_expression.transition=v;break;case 118:p.vocal_expression.formant_repair=v;break;case 119:p.vocal_expression.spectral_residual_mix=v;break;case 120:p.vocal_expression.character=v;break;case 121:p.vocal_expression.mix=v;break;
      case 122:p.vocal_expression.sequential_stage_mix=v;break;case 123:p.vocal_expression.aperiodic_protection=v;break;
      default:
        if(id>=37&&id<=52){int b=(id-37)/4, f=(id-37)%4; if(f==0)p.eq_type[b]=static_cast<int>(v*5.99f);else if(f==1)p.eq_frequency_hz[b]=20.0f*std::pow(1000.0f,v);else if(f==2)p.eq_gain_db[b]=(v-.5f)*36.0f;else p.eq_q[b]=.15f*std::pow(80.0f,v);}
        else if(id>=101&&id<=112){int route=(id-101)/3,field=(id-101)%3;if(field==0)p.sound_space.routes[route].source=static_cast<int>(v*7.99f);else if(field==1)p.sound_space.routes[route].destination=static_cast<int>(v*7.99f);else p.sound_space.routes[route].depth=(v-.5f)*2.0f;}
        break;
    } apply_macros();
}

void MonkeysEarEngine::set_sample_deck_settings(const SampleDeckSettings& settings) {
    // Deck behaviour lives in PresetData (single source of truth for recall);
    // map the struct onto the preset fields and apply through the macro path
    // so later apply_macros() calls cannot silently revert it.
    auto& p = preset_manager_.mutable_current();
    p.sample_deck_enabled = settings.enabled;
    p.sample_deck_trigger_slot = clamp(settings.trigger_slot, 0, kSampleDeckSlots - 1);
    p.sample_deck_base_note = clamp(settings.base_note, 0, 127);
    p.sample_deck_level = clamp(settings.level, 0.0f, 2.0f);
    p.sample_deck_attack = clamp(settings.attack_seconds, 0.0f, 0.1f);
    p.sample_deck_release = clamp(settings.release_seconds, 0.0f, 0.5f);
    p.sample_deck_one_shot = settings.one_shot;
    p.sample_deck_loop = settings.loop_slices;
    apply_macros();
    // apply_macros preserves the deck's current routing flag; sync the
    // caller's value through the direct deck API.
    SampleDeckSettings merged = sample_deck_.settings();
    merged.trigger_from_midi = settings.trigger_from_midi;
    sample_deck_.set_settings(merged);
}

void MonkeysEarEngine::handle_midi_note_on(int note,float velocity,int channel,int note_id) {
    if(note<0||note>127||channel<0||channel>15||!finite32(velocity))return;
    velocity=clamp(velocity,0.0f,1.0f);
    current_midi_note_=note;
    last_velocity_=clamp(velocity,0.f,1.f);
    apply_macros();
    voice_manager_.note_on(note,velocity,channel,note_id);
    if (sample_deck_.settings().enabled && sample_deck_.settings().trigger_from_midi) {
        sample_deck_.trigger_note(note, velocity, kSampleDeckNoteIdBase + sample_note_seq_);
        sample_note_seq_ = (sample_note_seq_ + 1) & 0x3FFF;
    }
}

void MonkeysEarEngine::handle_midi_note_off(int note,int channel,int note_id) {
    voice_manager_.note_off(note,channel,note_id);
    sample_deck_.release_note(note);
}

void MonkeysEarEngine::handle_midi_poly_pressure(int note,int channel,int note_id,float pressure) {
    if (!finite32(pressure)) return;
    pressure=clamp(pressure,0.0f,1.0f);
    voice_manager_.set_poly_pressure(note,channel,note_id,pressure);
}

void MonkeysEarEngine::handle_midi_pitch_bend(float semitones) {
    if (!finite32(semitones)) return;
    float range=preset_manager_.get_current().pitch_bend_range;
    voice_manager_.set_pitch_bend(clamp(semitones,-range,range));
}

void MonkeysEarEngine::handle_midi_cc(int cc_number, float value_0_to_1) {
    if(!finite32(value_0_to_1))return;
    switch (cc_number) {
        case 64: voice_manager_.set_sustain_pedal(value_0_to_1>=.5f); break;
        case 120: reset(); break; // MIDI All Sounds Off
        case 123: handle_all_notes_off(); break; // MIDI All Notes Off
        case 1:  set_aftertouch(value_0_to_1); break;
        case 74: set_macro(MACRO_CUTOFF, value_0_to_1); break;
        case 71: set_macro(MACRO_RESONANCE, value_0_to_1); break;
        case 91: set_macro(MACRO_SPACE, value_0_to_1); break;
        case 93: set_macro(MACRO_DELAY, value_0_to_1); break;
        default: break;
    }
}

void MonkeysEarEngine::handle_all_notes_off() {
    voice_manager_.all_notes_off();
    sample_deck_.all_notes_off();
}

void MonkeysEarEngine::process_block(
    const float* input_l,
    const float* input_r,
    float* output_l,
    float* output_r,
    size_t num_samples
) {
    latency_meter_.set_block_size(num_samples);
    latency_meter_.start_block();

    const PresetData& p = preset_manager_.get_current();
    if (p.eco_mode == 2 || p.eco_mode == 3) {
        EcosystemStreamFrame vpeer{}, apeer{};
        const bool has_v = eco_bus_.read_vocal(p.eco_slot, vpeer) && vpeer.active;
        const bool has_a = eco_bus_.read_aux_eq(p.eco_slot, apeer) && apeer.active;
        if (has_v || has_a) {
            eco_peer_active_ = true;
            const EcosystemStreamFrame& pitch_src = has_v ? vpeer : apeer;
            eco_peer_pitch_cents_ = pitch_src.pitch_cents;
            eco_peer_confidence_ = pitch_src.pitch_confidence;
            std::array<float, OnionSkinEQ::kNumBands> merged_occ{};
            for (size_t b = 0; b < OnionSkinEQ::kNumBands; ++b) {
                const float vo = has_v ? vpeer.spectral_occupancy[b] : 0.0f;
                const float ao = has_a ? apeer.spectral_occupancy[b] : 0.0f;
                merged_occ[b] = std::max(vo, ao);
            }
            onion_eq_.set_peer_occupancy(merged_occ, p.eco_peer_weight);
        } else {
            eco_peer_active_ = false;
            onion_eq_.set_peer_occupancy({}, 0.0f);
        }
    } else {
        eco_peer_active_ = false;
        onion_eq_.set_peer_occupancy({}, 0.0f);
    }

    float block_energy_sq = 0.0f;
    pattern_sequencer_.process(*this, num_samples, [&](size_t offset, size_t chunk) {
        if (chunk == 0) return;
        const float* in_l_ptr = input_l ? (input_l + offset) : nullptr;
        const float* in_r_ptr = input_r ? (input_r + offset) : nullptr;
        render_audio_span(in_l_ptr, in_r_ptr, output_l + offset, output_r + offset, chunk, block_energy_sq);
    });

    if (p.eco_mode == 1 || p.eco_mode == 3) {
        EcosystemStreamFrame pub{};
        pub.frame_id = ++eco_frame_counter_;
        pub.role = 1;
        pub.active = true;
        pub.midi_note = current_midi_note_;
        const size_t active_voices = voice_manager_.active_voice_count();
        pub.note_gate = (active_voices > 0) ? 1.0f : 0.0f;
        pub.pitch_cents = (current_midi_note_ >= 0) ? (static_cast<float>(current_midi_note_ - 69) * 100.0f) : 0.0f;
        pub.pitch_confidence = (active_voices > 0) ? 1.0f : (audio_envelope_ > 0.02f ? external_sub_.confidence() : 0.0f);
        pub.velocity = last_velocity_;
        pub.loudness = clamp(std::sqrt(block_energy_sq / static_cast<float>(std::max<size_t>(1, num_samples))), 0.0f, 1.0f);
        pub.spectral_occupancy = onion_eq_.self_occupancy();
        eco_bus_.publish_synth(p.eco_slot, pub);
    }

    latency_meter_.end_block();
}

void MonkeysEarEngine::render_audio_span(
    const float* input_l,
    const float* input_r,
    float* output_l,
    float* output_r,
    size_t num_samples,
    float& block_energy_sq
) {
    const PresetData& p = preset_manager_.get_current();
    float env_amt = p.filter_env_amount;
    const float gesture_coeff=1.0f-std::exp(-1.0f/(sample_rate_*.012f));
    const float drift_target=field_unit(p.performance_drift);
    const float fracture_target=field_unit(p.performance_fracture);

    for (size_t i = 0; i < num_samples; ++i) {
        // Performance field: smooth manual/host gesture edits before they
        // meet existing nonlinear synth paths (no zipper or new DSP graph).
        performance_drift_smoothed_+=(drift_target-performance_drift_smoothed_)*gesture_coeff;
        performance_fracture_smoothed_+=(fracture_target-performance_fracture_smoothed_)*gesture_coeff;
        // DRIFT exposes even a previously dormant LFO without rewriting
        // the patch's stored LFO depth. Zero is the exact legacy behavior.
        lfo1_.set_depth(clamp(p.lfo1_depth+performance_drift_smoothed_*.65f,0.f,1.f));
        float lfo_val = shape_modulation(lfo1_.process(), p.motion_curve);
        voice_manager_.set_lfo_morph_mod(lfo_val * p.lfo_to_morph);

        float filter_env = 0.0f;
        const auto& prior_state=chrono_body_.get_state();
        float fast=clamp(std::sqrt(std::max(0.0f,prior_state.energy_fast))*2.0f,0.0f,1.0f);
        float old_slow=clamp(std::sqrt(std::max(0.f,prior_state.energy_slow))*2.f,0.f,1.f);
        const auto gesture=evaluate_performance_field(
            performance_drift_smoothed_,performance_fracture_smoothed_,lfo_val,
            fast,old_slow,clamp(prior_state.velocity/900.f,-1.f,1.f),
            last_velocity_,aftertouch_);
        // 1. Existing synth voices and cross-FM, now played as one gesture.
        float fm_mod=fm_motion_.process(lfo_val*p.mod_lfo_fm + fast*p.mod_state_fast_fm);
        voice_manager_.set_fm_amount(clamp(p.osc_fm_amount + fm_mod*.45f+
                                          gesture.fm_offset,0.0f,1.0f));
        voice_manager_.set_vibrato(std::sin(static_cast<float>(modulation_counter_)*TWO_PI*5.3f/sample_rate_) * p.vibrato_depth_semitones + aftertouch_*p.vibrato_depth_semitones*.35f);
        float synth_weight=0.0f;
        float synth_l=0.0f, synth_r=0.0f;
        voice_manager_.process_stereo_split(filter_env, synth_weight, synth_l, synth_r);
        float synth_sample = 0.5f * (synth_l + synth_r);

        // 2. Live External Audio Ingest & Preamp/Conditioning
        float ext_sample = 0.0f;
        if (input_l != nullptr) {
            ext_sample = (input_r != nullptr) ? 0.5f * (input_l[i] + input_r[i]) : input_l[i];
        }
        float tracked_sub=external_sub_.process(ext_sample);
        float blended_ext = audio_input_.process_sample(ext_sample, synth_sample);
        blended_ext = audio_input_.process_vocal_sample(blended_ext, external_sub_.tracked_frequency_hz(), external_sub_.confidence());
        audio_envelope_ += (std::abs(ext_sample)-audio_envelope_) * (std::abs(ext_sample)>audio_envelope_?.02f:.0008f);

        // 2b. Wave 3 sample deck: fixed-capacity samples/captures, silent
        // unless enabled (zero contribution when idle). The capture path
        // records the raw external input only.
        const float deck_sample = sample_deck_.process_sample(ext_sample);

        // 3. Routing Mode Resolution
        float exciter = 0.0f;
        if (p.input_route_mode == 2) {
            // Pure External Audio Processor (Guitar / Mic / Recorded Audio)
            exciter = (input_l != nullptr) ? blended_ext : 0.0f;
        } else if (p.input_route_mode == 1) {
            // Hybrid Blend Mode
            exciter = blended_ext;
        } else {
            // Synth Instrument Primary (if mic blend macro > 0, blend in external audio)
            exciter = (p.macros[MACRO_MIC_BLEND] > 0.001f) ? blended_ext : synth_sample;
        }
        // Sample deck sums into the resolved exciter when enabled so loaded
        // samples/captures can play in any route mode.
        if (sample_deck_.settings().enabled) exciter += deck_sample;

        // 4. Cody's Chrono-Stateful Resonant Body
        // (Multiscale State -> Resistance -> Repulsion -> Signed Coupling)
        float stateful_source = chrono_body_.process_sample(exciter);

        const auto& state=chrono_body_.get_state();
        float direction=clamp(state.velocity/900.0f,-1.0f,1.0f);
        float slow=clamp(std::sqrt(std::max(0.0f,state.energy_slow))*2.0f,0.0f,1.0f);

        // 5. State Variable Filter (with envelope and LFO modulation)
        float filter_motion=cutoff_motion_.process(lfo_val*p.mod_lfo_cutoff + direction*p.mod_state_direction_filter + aftertouch_*p.aftertouch_filter + (last_velocity_-.5f)*p.velocity_tone + gesture.filter_offset);
        float resonance_mod=resonance_motion_.process(lfo_val*p.mod_lfo_resonance);
        float mod_env = filter_env*env_amt + filter_motion;
        float filtered = filter_.process(stateful_source, clamp(mod_env,-1.0f,1.0f), 1.0f);

        // 6. Tube Drive Stage (with dynamic cathode sag memory)
        float drive_mod=drive_motion_.process(lfo_val*p.mod_lfo_drive + audio_envelope_*p.mod_audio_envelope_drive + aftertouch_*p.aftertouch_drive);
        if((modulation_counter_++ & 15u)==0u){
            drive_tube_.set_drive(clamp(p.macros[MACRO_DRIVE]+drive_mod*.5f+
                                       gesture.drive_offset,0.0f,1.0f));
            tube_rack_.set_drive_modulation(clamp((p.macros[MACRO_DRIVE]-.30f)*.9f+drive_mod*.5f+
                                                  gesture.drive_offset,-1.0f,1.0f));
            resonator_cab_.set_body_size(clamp(.6f+p.macros[MACRO_BODY]*1.4f+slow*p.mod_state_slow_resonator,0.4f,2.2f));
            float base_cutoff=40.0f*std::pow(450.0f,p.macros[MACRO_CUTOFF]);
            base_cutoff*=std::pow(2.0f,p.filter_key_tracking*(static_cast<float>(current_midi_note_)-60.0f)/12.0f);
            filter_.set_stage(0,static_cast<FilterMode>(clamp(p.filter_mode_a,0,4)),base_cutoff,
                clamp(.05f+p.macros[MACRO_RESONANCE]*.85f+resonance_mod*.35f,0.0f,.98f),p.filter_drive,p.filter_slope_a_24db);
        }
        // Exactly one existing character-path insertion, no parallel DSP
        // product. Old presets remain bitwise on the original tube processor.
        float driven=p.tube_rack.enabled?tube_rack_.process(filtered):drive_tube_.process(filtered);

        // 7. Modal Cabinet Resonator
        float resonated = resonator_cab_.process(driven);
        resonated = growth_resonator_.process(resonated);

        float weight = synth_weight;
        if(p.input_route_mode==2) weight = weight_lowpass_.process(ext_sample) * p.fundamental_mix + tracked_sub*p.sub_mix;
        else if(p.input_route_mode==1) weight = lerp(synth_weight, weight_lowpass_.process(ext_sample)*p.fundamental_mix+tracked_sub*p.sub_mix, p.macros[MACRO_MIC_BLEND]);
        weight=weight_lowpass_.process(weight);
        float sub_move=sub_motion_.process(lfo_val*p.mod_lfo_sub_blend + slow*p.mod_state_slow_balance+
                                           gesture.sub_offset);
        float character_layer=resonated*p.character_level;
        float weight_layer=weight*p.source_level*clamp(1.0f+sub_move*.6f,0.1f,1.8f);
        float center_hz=midi_to_freq(static_cast<float>(current_midi_note_));
        if(p.input_route_mode!=0&&external_sub_.confidence()>.30f)center_hz=external_sub_.tracked_frequency_hz();
        if(eco_peer_active_ && p.eco_pitch_follow > 0.01f && eco_peer_confidence_ > 0.25f) {
            float peer_hz = 440.0f * std::pow(2.0f, eco_peer_pitch_cents_ / 1200.0f);
            center_hz = lerp(center_hz, clamp(peer_hz, 40.0f, 1800.0f), p.eco_pitch_follow);
        }
        SoundSpaceSources space_sources{
            clamp(lfo_val+gesture.space_lfo,-1.0f,1.0f),
            filter_env,fast,slow,direction,aftertouch_,last_velocity_,audio_envelope_
        };
        float recombined=sound_space_.process(character_layer,weight_layer,center_hz,space_sources);
        float eq_freq=lfo_val*p.mod_lfo_eq_frequency*.75f;
        float eq_gain=lfo_val*p.mod_lfo_eq_gain*9.0f;
        float equalized=eq_.process(recombined,eq_freq,eq_gain);
        const float self_pitch_conf = (voice_manager_.active_voice_count() > 0)
            ? 1.0f
            : ((p.input_route_mode != 0) ? external_sub_.confidence() : 0.0f);
        onion_eq_.set_self_pitch(center_hz, self_pitch_conf);
        equalized = onion_eq_.process_sample(equalized, weight_layer + ext_sample * 0.5f);

        // 8. Stereo Ping-Pong Delay + True Stereo Unison Side Panorama
        const float stereo_side = (p.input_route_mode == 0 && p.macros[MACRO_MIC_BLEND] <= 0.001f)
            ? (0.5f * (synth_l - synth_r) * p.character_level)
            : 0.0f;
        float delayed_l = 0.0f;
        float delayed_r = 0.0f;
        delay_.process(equalized + stereo_side, equalized - stereo_side, delayed_l, delayed_r);

        // 9. FDN Algorithmic Reverb
        float reverbed_l = 0.0f;
        float reverbed_r = 0.0f;
        fdn_reverb_.process(delayed_l, delayed_r, reverbed_l, reverbed_r);

        // 10. Master Gain & Zero-Latency Safety Limiter
        // One shared envelope preserves stereo balance. Host automation and
        // factory patch changes cannot introduce a one-sample output jump.
        // Steady-state gain is identical to the previous processing path.
        const float audible_gain=master_gain_motion_.process(master_volume_);
        float out_l = reverbed_l * audible_gain;
        float out_r = reverbed_r * audible_gain;
        const auto dc_block=[this](float input,int channel) {
            input=sanitize(input);
            const float output=sanitize(input-output_dc_x_[channel]+output_dc_coefficient_*output_dc_y_[channel]);
            output_dc_x_[channel]=input; output_dc_y_[channel]=output;
            return output;
        };
        out_l=dc_block(out_l,0);out_r=dc_block(out_r,1);
        safety_limiter_.process(out_l, out_r);

        block_energy_sq += 0.5f * (out_l * out_l + out_r * out_r);
        output_l[i] = out_l;
        output_r[i] = out_r;
    }
}

LatencyStats MonkeysEarEngine::get_latency_stats() const {
    return latency_meter_.get_stats();
}

} // namespace monkeys_ear
