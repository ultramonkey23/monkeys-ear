#include "monkeys_ear/preset.h"
#include <sstream>
#include <iomanip>
#include <cstdio>
#include <cstring>

namespace monkeys_ear {

PresetData::PresetData()
    : name("Init Patch"),
      master_gain_db(0.0f),
      synth_waveform(0),
      sub_mix(0.20f),
      fundamental_mix(0.20f),
      sub_ratio_denominator(2),
      sub_phase(0.0f),
      sub_polarity_inverted(false),
      sub_saturation(0.0f),
      sub_envelope_amount(1.0f),
      source_level(0.85f),
      character_level(0.75f),
      noise_mix(0.02f),
      amp_attack(0.005f),
      amp_decay(0.150f),
      amp_sustain(0.70f),
      amp_release(0.250f),
      filter_attack(0.010f),
      filter_decay(0.200f),
      filter_sustain(0.30f),
      filter_release(0.300f),
      filter_env_amount(0.50f),
      osc_fm_amount(0.0f),
      osc2_semi(0),
      osc_hard_sync(false),
      state_resistance(0.35f),
      state_repulsion(0.40f),
      state_coupling(0.30f),
      state_persistence(0.50f),
      state_enabled(true),
      lfo1_rate_hz(1.5f),
      lfo1_depth(0.0f),
      input_route_mode(0),
      filter_mode_a(0), filter_mode_b(0), filter_cutoff_b_hz(12000.0f),
      filter_resonance_b(0.05f), filter_drive(0.0f), filter_wet(1.0f),
      filter_routing(0), filter_slope_a_24db(false), filter_slope_b_24db(false),
      filter_key_tracking(0.0f),
      eq_type{{0,0,0,0}}, eq_frequency_hz{{55.0f,250.0f,1800.0f,9000.0f}},
      eq_gain_db{{0,0,0,0}}, eq_q{{0.707f,0.8f,1.0f,0.707f}},
      eq_bypass(false), eq_gain_compensation(true),
      lfo1_waveform(0), motion_curve(0.35f), mod_lfo_cutoff(0.0f),
      mod_lfo_resonance(0.0f), mod_lfo_fm(0.0f), mod_lfo_sub_blend(0.0f),
      mod_lfo_drive(0.0f), mod_lfo_eq_frequency(0.0f), mod_lfo_eq_gain(0.0f),
      mod_state_direction_filter(0.0f), mod_state_fast_fm(0.0f),
      mod_state_slow_balance(0.0f), mod_state_slow_resonator(0.0f),
      mod_audio_envelope_drive(0.0f), mono_mode(false), legato(false),
      portamento_seconds(0.0f), pitch_bend_range(2.0f), vibrato_depth_semitones(0.0f),
      velocity_tone(0.0f), aftertouch_filter(0.0f), aftertouch_drive(0.0f) {
    macros[MACRO_CUTOFF] = 0.65f;     // Open bright cutoff
    macros[MACRO_RESONANCE] = 0.25f;  // Moderate bite
    macros[MACRO_DRIVE] = 0.30f;      // Warm tube drive
    macros[MACRO_BODY] = 0.40f;       // Acoustic chassis body
    macros[MACRO_DELAY] = 0.25f;      // Subtle stereo delay
    macros[MACRO_SPACE] = 0.35f;      // FDN Reverb room
    macros[MACRO_MIC_BLEND] = 0.0f;   // Synth primary (mic 0.0)
    macros[MACRO_CHARACTER] = 0.50f;  // Dynamic cathode sag
}

std::string PresetData::serialize() const {
    std::ostringstream oss;
    oss << std::setprecision(9);
    oss << "NAME=" << name << "\n";
    for (size_t i = 0; i < NUM_MACROS; ++i) {
        oss << "MACRO_" << i << "=" << macros[i] << "\n";
    }
    oss << "MASTER_GAIN=" << master_gain_db << "\n";
    oss << "WAVEFORM=" << synth_waveform << "\n";
    oss << "SUB_MIX=" << sub_mix << "\n";
    oss << "FUND_MIX=" << fundamental_mix << "\nSUB_RATIO=" << sub_ratio_denominator << "\n";
    oss << "SUB_PHASE=" << sub_phase << "\nSUB_POLARITY=" << (sub_polarity_inverted?1:0) << "\n";
    oss << "SUB_SAT=" << sub_saturation << "\nSUB_ENV=" << sub_envelope_amount << "\n";
    oss << "SOURCE_LEVEL=" << source_level << "\nCHAR_LEVEL=" << character_level << "\n";
    oss << "NOISE_MIX=" << noise_mix << "\n";
    oss << "AMP_A=" << amp_attack << "\n";
    oss << "AMP_D=" << amp_decay << "\n";
    oss << "AMP_S=" << amp_sustain << "\n";
    oss << "AMP_R=" << amp_release << "\n";
    oss << "FLT_A=" << filter_attack << "\n";
    oss << "FLT_D=" << filter_decay << "\n";
    oss << "FLT_S=" << filter_sustain << "\n";
    oss << "FLT_R=" << filter_release << "\n";
    oss << "FLT_ENV=" << filter_env_amount << "\n";
    oss << "OSC_FM=" << osc_fm_amount << "\n";
    oss << "OSC2_SEMI=" << osc2_semi << "\n";
    oss << "OSC_SYNC=" << (osc_hard_sync ? 1 : 0) << "\n";
    oss << "STATE_RESIST=" << state_resistance << "\n";
    oss << "STATE_REPEL=" << state_repulsion << "\n";
    oss << "STATE_COUPLE=" << state_coupling << "\n";
    oss << "STATE_PERSIST=" << state_persistence << "\n";
    oss << "STATE_EN=" << (state_enabled ? 1 : 0) << "\n";
    oss << "LFO1_RATE=" << lfo1_rate_hz << "\n";
    oss << "LFO1_DEPTH=" << lfo1_depth << "\n";
    oss << "ROUTE_MODE=" << input_route_mode << "\n";
    oss << "FILTER_MODE_A=" << filter_mode_a << "\nFILTER_MODE_B=" << filter_mode_b << "\n";
    oss << "FILTER_CUTOFF_B=" << filter_cutoff_b_hz << "\nFILTER_RES_B=" << filter_resonance_b << "\n";
    oss << "FILTER_DRIVE=" << filter_drive << "\nFILTER_WET=" << filter_wet << "\nFILTER_ROUTING=" << filter_routing << "\n";
    oss << "FILTER_SLOPE_A=" << (filter_slope_a_24db?1:0) << "\nFILTER_SLOPE_B=" << (filter_slope_b_24db?1:0) << "\nFILTER_KEYTRACK=" << filter_key_tracking << "\n";
    for (size_t i=0;i<4;++i) oss << "EQ"<<i<<"_TYPE="<<eq_type[i]<<"\nEQ"<<i<<"_FREQ="<<eq_frequency_hz[i]<<"\nEQ"<<i<<"_GAIN="<<eq_gain_db[i]<<"\nEQ"<<i<<"_Q="<<eq_q[i]<<"\n";
    oss << "EQ_BYPASS="<<(eq_bypass?1:0)<<"\nEQ_GAIN_COMP="<<(eq_gain_compensation?1:0)<<"\n";
    oss << "LFO1_WAVE="<<lfo1_waveform<<"\nMOTION_CURVE="<<motion_curve<<"\n";
    oss << "MOD_LFO_CUTOFF="<<mod_lfo_cutoff<<"\nMOD_LFO_RES="<<mod_lfo_resonance<<"\nMOD_LFO_FM="<<mod_lfo_fm<<"\nMOD_LFO_SUB="<<mod_lfo_sub_blend<<"\nMOD_LFO_DRIVE="<<mod_lfo_drive<<"\nMOD_LFO_EQ_FREQ="<<mod_lfo_eq_frequency<<"\nMOD_LFO_EQ_GAIN="<<mod_lfo_eq_gain<<"\n";
    oss << "MOD_STATE_DIR_FILTER="<<mod_state_direction_filter<<"\nMOD_STATE_FAST_FM="<<mod_state_fast_fm<<"\nMOD_STATE_SLOW_BAL="<<mod_state_slow_balance<<"\nMOD_STATE_SLOW_RESO="<<mod_state_slow_resonator<<"\nMOD_AUDIO_ENV_DRIVE="<<mod_audio_envelope_drive<<"\n";
    oss << "MONO="<<(mono_mode?1:0)<<"\nLEGATO="<<(legato?1:0)<<"\nPORTAMENTO="<<portamento_seconds<<"\nBEND_RANGE="<<pitch_bend_range<<"\nVIBRATO="<<vibrato_depth_semitones<<"\nVELOCITY_TONE="<<velocity_tone<<"\nAFTERTOUCH_FILTER="<<aftertouch_filter<<"\nAFTERTOUCH_DRIVE="<<aftertouch_drive<<"\n";
    const auto& s=sound_space;
    oss<<"SPACE_ENABLED="<<(s.enabled?1:0)<<"\nSPACE_PITCH_BOUND="<<s.pitch_bound_cents<<"\nSPACE_HARM_BOUND="<<s.harmonic_bound_cents<<"\nSPACE_MODAL_BOUND="<<s.modal_bound_cents<<"\n";
    oss<<"SPACE_RATE="<<s.movement_hz<<"\nSPACE_ATTRACT="<<s.attraction<<"\nSPACE_RESIST="<<s.resistance<<"\nSPACE_REPEL="<<s.repulsion<<"\nSPACE_FREQ_FREEDOM="<<s.frequency_freedom<<"\nSPACE_ENERGY_WIDEN="<<s.energy_widen<<"\n";
    oss<<"SPACE_ATTACK="<<s.attack_freedom<<"\nSPACE_RELEASE="<<s.release_relaxation<<"\nSPACE_PITCH_MIX="<<s.pitch_mix<<"\nSPACE_HARM_MIX="<<s.harmonic_mix<<"\nSPACE_MODAL_MIX="<<s.modal_mix<<"\nSPACE_SPECTRAL_DB="<<s.spectral_depth_db<<"\nSPACE_PRIORITY="<<s.spectral_priority<<"\nSPACE_PHASE="<<s.phase_offset_cycles<<"\nSPACE_PHASE_COUPLE="<<s.phase_coupling<<"\n";
    for(size_t i=0;i<s.routes.size();++i)oss<<"SPACE_ROUTE"<<i<<"_SOURCE="<<s.routes[i].source<<"\nSPACE_ROUTE"<<i<<"_DEST="<<s.routes[i].destination<<"\nSPACE_ROUTE"<<i<<"_DEPTH="<<s.routes[i].depth<<"\n";
    const auto& v=vocal_expression;
    oss<<"VOCAL_ENABLED="<<(v.enabled?1:0)<<"\nVOCAL_CORRECTION="<<v.correction_strength<<"\nVOCAL_DRIFT="<<v.drift_retention<<"\nVOCAL_VIBRATO="<<v.vibrato_retention<<"\nVOCAL_TRANSITION="<<v.transition<<"\nVOCAL_FORMANT="<<v.formant_repair<<"\nVOCAL_RESIDUAL="<<v.spectral_residual_mix<<"\nVOCAL_CHARACTER="<<v.character<<"\nVOCAL_MIX="<<v.mix<<"\nVOCAL_SEQUENTIAL="<<v.sequential_stage_mix<<"\nVOCAL_APERIODIC_PROTECTION="<<v.aperiodic_protection<<"\n";
    const auto& t=v.target;
    oss<<"VOCAL_ARTICULATION="<<t.articulation<<"\nVOCAL_PORTAMENTO="<<t.portamento<<"\nVOCAL_TRANSITION_PRESERVATION="<<t.transition_preservation<<"\nVOCAL_TARGET_HYSTERESIS="<<t.target_hysteresis<<"\nVOCAL_ONSET_PROTECTION="<<t.onset_protection<<"\nVOCAL_DIRECTIONALITY="<<t.directionality<<"\n";
    const auto& tuning=t.tuning;
    oss<<"VOCAL_TUNING_BUILTIN="<<static_cast<int>(tuning.builtin)<<"\nVOCAL_TUNING_ROOT="<<tuning.root_cents<<"\nVOCAL_TUNING_PERIOD="<<tuning.period_cents<<"\nVOCAL_TUNING_COUNT="<<static_cast<int>(tuning.degree_count)<<"\nVOCAL_TUNING_LABEL="<<tuning.name()<<"\n";
    for(uint8_t i=0;i<tuning.degree_count;++i){const auto& d=tuning.degrees[i];oss<<"VOCAL_DEGREE_"<<static_cast<int>(i)<<"="<<d.cents<<","<<d.gravity<<","<<d.ascending_gravity<<","<<d.descending_gravity<<","<<(d.enabled?1:0)<<","<<d.metadata<<"\n";}
    // Tube rack is part of the SAME patch as the rest of the instrument.
    oss<<"TUBE_ENABLE="<<(tube_rack.enabled?1:0)<<"\nTUBE_PARALLEL="<<(tube_rack.parallel?1:0)
       <<"\nTUBE_SUPPLY="<<tube_rack.shared_supply<<"\nTUBE_OUTPUT="<<tube_rack.output
       <<"\nTUBE_ADAA="<<(tube_rack.antialias?1:0)<<"\n";
    for(size_t i=0;i<tube_rack.slots.size();++i){
        const auto& t=tube_rack.slots[i];
        oss<<"TUBE"<<i<<"_ENABLE="<<(t.enabled?1:0)<<"\nTUBE"<<i<<"_FLAVOR="<<t.flavor
           <<"\nTUBE"<<i<<"_DRIVE="<<t.drive<<"\nTUBE"<<i<<"_BIAS="<<t.bias
           <<"\nTUBE"<<i<<"_LOAD="<<t.plate_load<<"\nTUBE"<<i<<"_SAG="<<t.sag
           <<"\nTUBE"<<i<<"_COUPLING="<<t.coupling<<"\nTUBE"<<i<<"_MIX="<<t.mix<<"\n";
    }
    oss<<"LFO_TEMPO_SYNC="<<(lfo_tempo_sync?1:0)<<"\nTEMPO_BPM="<<tempo_bpm
       <<"\nLFO_SUBDIVISION="<<lfo_subdivision
       <<"\nLFO_FOLLOW_HOST="<<(lfo_follow_host_tempo?1:0)
       <<"\nLFO_GROOVE="<<lfo_groove
       <<"\nPERFORMANCE_DRIFT="<<performance_drift
       <<"\nPERFORMANCE_FRACTURE="<<performance_fracture
       <<"\nWAVE_A_FAMILY="<<wave_a_family
       <<"\nWAVE_B="<<wave_b
       <<"\nWAVE_MORPH="<<wave_morph
       <<"\nPHASE_WARP="<<phase_warp
       <<"\nWAVE_FOLD="<<wave_fold
       <<"\nOSC_UNISON="<<osc_unison
       <<"\nUNISON_DETUNE="<<unison_detune_cents
       <<"\nSUB_HARMONICS="<<sub_harmonics
       <<"\nENV_TO_MORPH="<<env_to_morph
       <<"\nLFO_TO_MORPH="<<lfo_to_morph
       <<"\nGEN_SHAPE="<<gen_shape
       <<"\nGEN_ODD_EVEN="<<gen_odd_even
       <<"\nGEN_TILT="<<gen_tilt
       <<"\nGEN_FORMANT="<<gen_formant
       <<"\nONION_ENABLED="<<(onion_enabled?1:0)
       <<"\nONION_INTENT="<<onion_intent
       <<"\nONION_AMOUNT="<<onion_amount
       <<"\nONION_SENSITIVITY="<<onion_sensitivity
       <<"\nONION_LOW_PROTECT="<<onion_low_protect
       <<"\nONION_TRANSIENT_PROTECT="<<onion_transient_protect
       <<"\nECO_MODE="<<eco_mode
       <<"\nECO_SLOT="<<eco_slot
       <<"\nECO_PEER_WEIGHT="<<eco_peer_weight
       <<"\nECO_PITCH_FOLLOW="<<eco_pitch_follow
       <<"\nOSC2_WAVE="<<osc2_wave
       <<"\nOSC2_FINE_CENTS="<<osc2_fine_cents
       <<"\nRING_MOD_MIX="<<ring_mod_mix
       <<"\nUNISON_WIDTH="<<unison_width
       <<"\nANALOG_DRIFT="<<analog_drift
       <<"\nAUTO_MORPH_RATE="<<auto_morph_rate
       <<"\nMORPH_CURVE="<<morph_curve
       <<"\nOSC_BALANCE="<<osc_balance
       <<"\nONION_TILT_DB="<<onion_tilt_db
       <<"\nONION_Q_FOCUS="<<onion_q_focus
       <<"\nONION_AIR_DB="<<onion_air_db
       <<"\nONION_HARM_PROTECT="<<onion_harmonic_protect
       <<"\nPAT_ENABLED="<<(pattern_enabled?1:0)
       <<"\nPAT_INDEX="<<pattern_index
       <<"\nPAT_STEPS="<<pattern_steps
       <<"\nPAT_DIV="<<pattern_division
       <<"\nPAT_QUANT="<<pattern_quantize
       <<"\nPAT_GATE="<<pattern_gate
       <<"\nPAT_TRANSPOSE="<<pattern_transpose;
    oss <<"\nSD_ENABLED="<<(sample_deck_enabled?1:0)
       <<"\nSD_SLOT="<<sample_deck_trigger_slot
       <<"\nSD_BASE_NOTE="<<sample_deck_base_note
       <<"\nSD_LEVEL="<<sample_deck_level
       <<"\nSD_ATTACK="<<sample_deck_attack
       <<"\nSD_RELEASE="<<sample_deck_release
       <<"\nSD_ONE_SHOT="<<(sample_deck_one_shot?1:0)
       <<"\nSD_LOOP="<<(sample_deck_loop?1:0);
    for (int s = 0; s < kSampleDeckSlots; ++s) {
        if (sample_deck_slice_counts[static_cast<size_t>(s)] <= 0) continue;
        oss << "\nSD_MAP_" << s << "=";
        for (int i = 0; i < sample_deck_slice_counts[static_cast<size_t>(s)]; ++i) {
            if (i) oss << ",";
            const auto& sl = sample_deck_slices[static_cast<size_t>(s)][static_cast<size_t>(i)];
            oss << sl.start_frame << ":" << sl.end_frame;
        }
    }
    for (size_t i = 0; i < 8; ++i) {
        oss << "\nGEN_H" << (i + 1) << "=" << gen_harmonics[i];
    }
    for (size_t i = 0; i < 24; ++i) {
        oss << "\nONION_BAND_" << i << "=" << onion_band_db[i];
    }
    if (!growth_snapshot.empty()) oss << "\nGROWTH_SNAPSHOT=" << growth_snapshot;
    oss << "\n";
    return oss.str();
}

namespace {
// Bounded no-throw SD_ scalar parses: malformed values fall back to defaults
// instead of throwing through a host state callback.
int sd_parse_int(const std::string& text, int lo, int hi, int fallback) {
    char* end = nullptr;
    const long v = std::strtol(text.c_str(), &end, 10);
    if (end == text.c_str()) return fallback;
    return clamp(static_cast<int>(v), lo, hi);
}

float sd_parse_float(const std::string& text, float lo, float hi, float fallback) {
    char* end = nullptr;
    const float v = std::strtof(text.c_str(), &end);
    if (end == text.c_str() || !sample_finite(v)) return fallback;
    return clamp(v, lo, hi);
}

// Bounded no-throw chop-map parse: any malformed pair rejects the whole map
// (no partial silent state), then the caller commits atomically.
bool sd_parse_map(const std::string& value,
                  std::array<SampleSlice, kSampleDeckSlices>& out, int& count) {
    std::array<SampleSlice, kSampleDeckSlices> parsed{};
    int n = 0;
    std::size_t pos = 0;
    while (pos < value.size()) {
        if (n >= kSampleDeckSlices) return false;
        const std::size_t colon = value.find(':', pos);
        if (colon == std::string::npos || colon == pos) return false;
        const std::size_t comma = value.find(',', colon + 1);
        const std::size_t endpos = (comma == std::string::npos) ? value.size() : comma;
        if (endpos <= colon + 1) return false;
        const std::string token_a = value.substr(pos, colon - pos);
        const std::string token_b = value.substr(colon + 1, endpos - colon - 1);
        char* end_a = nullptr;
        char* end_b = nullptr;
        const long start = std::strtol(token_a.c_str(), &end_a, 10);
        const long stop = std::strtol(token_b.c_str(), &end_b, 10);
        if (end_a != token_a.c_str() + token_a.size()) return false;
        if (end_b != token_b.c_str() + token_b.size()) return false;
        if (start < 0 || stop < 0) return false;
        if (start >= stop || static_cast<std::size_t>(stop) > kSampleSlotMaxFrames) return false;
        parsed[static_cast<size_t>(n)].start_frame = static_cast<std::uint32_t>(start);
        parsed[static_cast<size_t>(n)].end_frame = static_cast<std::uint32_t>(stop);
        ++n;
        pos = endpos + 1;
    }
    if (n == 0) return false;
    out = parsed;
    count = n;
    return true;
}
} // namespace

bool PresetData::deserialize(const std::string& data) {
    // Legacy patches do not carry a graph. Never inherit a previous patch's
    // topology when deserializing into a reused PresetData instance.
    growth_snapshot.clear();
    // Legacy patches carry no SampleDeck keys either: reset to neutral so a
    // reused instance can never leak the previous patch's deck state.
    sample_deck_enabled = false;
    sample_deck_trigger_slot = 0;
    sample_deck_base_note = 60;
    sample_deck_level = 1.0f;
    sample_deck_attack = 0.002f;
    sample_deck_release = 0.008f;
    sample_deck_one_shot = true;
    sample_deck_loop = false;
    sample_deck_slice_counts = {};
    sample_deck_slices = {};
    std::istringstream iss(data);
    std::string line;
    while (std::getline(iss, line)) {
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        std::string val_str = line.substr(eq + 1);

        if (key == "GROWTH_SNAPSHOT") {
            // Bounded text length before the topology parser sees this field.
            growth_snapshot = val_str.size() <= 16384 ? val_str : std::string{};
        } else if (key == "NAME") {
            name = val_str;
        } else if (key.rfind("MACRO_", 0) == 0) {
            int idx = std::stoi(key.substr(6));
            if (idx >= 0 && idx < NUM_MACROS) {
                macros[idx] = std::stof(val_str);
            }
        } else if (key == "MASTER_GAIN") master_gain_db = std::stof(val_str);
        else if (key == "WAVEFORM") synth_waveform = std::stoi(val_str);
        else if (key == "SUB_MIX") sub_mix = std::stof(val_str);
        else if (key == "FUND_MIX") fundamental_mix = std::stof(val_str);
        else if (key == "SUB_RATIO") sub_ratio_denominator = std::stoi(val_str);
        else if (key == "SUB_PHASE") sub_phase = std::stof(val_str);
        else if (key == "SUB_POLARITY") sub_polarity_inverted = std::stoi(val_str)!=0;
        else if (key == "SUB_SAT") sub_saturation = std::stof(val_str);
        else if (key == "SUB_ENV") sub_envelope_amount = std::stof(val_str);
        else if (key == "SOURCE_LEVEL") source_level = std::stof(val_str);
        else if (key == "CHAR_LEVEL") character_level = std::stof(val_str);
        else if (key == "NOISE_MIX") noise_mix = std::stof(val_str);
        else if (key == "AMP_A") amp_attack = std::stof(val_str);
        else if (key == "AMP_D") amp_decay = std::stof(val_str);
        else if (key == "AMP_S") amp_sustain = std::stof(val_str);
        else if (key == "AMP_R") amp_release = std::stof(val_str);
        else if (key == "FLT_A") filter_attack = std::stof(val_str);
        else if (key == "FLT_D") filter_decay = std::stof(val_str);
        else if (key == "FLT_S") filter_sustain = std::stof(val_str);
        else if (key == "FLT_R") filter_release = std::stof(val_str);
        else if (key == "FLT_ENV") filter_env_amount = std::stof(val_str);
        else if (key == "OSC_FM") osc_fm_amount = std::stof(val_str);
        else if (key == "OSC2_SEMI") osc2_semi = std::stoi(val_str);
        else if (key == "OSC_SYNC") osc_hard_sync = (std::stoi(val_str) != 0);
        else if (key == "STATE_RESIST") state_resistance = std::stof(val_str);
        else if (key == "STATE_REPEL") state_repulsion = std::stof(val_str);
        else if (key == "STATE_COUPLE") state_coupling = std::stof(val_str);
        else if (key == "STATE_PERSIST") state_persistence = std::stof(val_str);
        else if (key == "STATE_EN") state_enabled = (std::stoi(val_str) != 0);
        else if (key == "LFO1_RATE") lfo1_rate_hz = std::stof(val_str);
        else if (key == "LFO1_DEPTH") lfo1_depth = std::stof(val_str);
        else if (key == "ROUTE_MODE") input_route_mode = std::stoi(val_str);
        else if (key == "LFO_TEMPO_SYNC") lfo_tempo_sync=std::stoi(val_str)!=0;
        else if (key == "TEMPO_BPM") tempo_bpm=clamp(std::stof(val_str),40.0f,240.0f);
        else if (key == "LFO_SUBDIVISION") lfo_subdivision=clamp(std::stoi(val_str),0,11);
        else if (key == "LFO_FOLLOW_HOST") lfo_follow_host_tempo=std::stoi(val_str)!=0;
        else if (key == "LFO_GROOVE") lfo_groove=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "PERFORMANCE_DRIFT") performance_drift=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "PERFORMANCE_FRACTURE") performance_fracture=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "WAVE_A_FAMILY") wave_a_family=clamp(std::stoi(val_str),0,5);
        else if (key == "WAVE_B") wave_b=clamp(std::stoi(val_str),0,8);
        else if (key == "WAVE_MORPH") wave_morph=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "PHASE_WARP") phase_warp=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "WAVE_FOLD") wave_fold=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "OSC_UNISON") osc_unison=clamp(std::stoi(val_str),1,5);
        else if (key == "UNISON_DETUNE") unison_detune_cents=clamp(std::stof(val_str),0.0f,50.0f);
        else if (key == "SUB_HARMONICS") sub_harmonics=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "ENV_TO_MORPH") env_to_morph=clamp(std::stof(val_str),-1.0f,1.0f);
        else if (key == "LFO_TO_MORPH") lfo_to_morph=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "GEN_SHAPE") gen_shape=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "GEN_ODD_EVEN") gen_odd_even=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "GEN_TILT") gen_tilt=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "GEN_FORMANT") gen_formant=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "ONION_ENABLED") onion_enabled=(std::stoi(val_str)!=0);
        else if (key == "ONION_INTENT") onion_intent=clamp(std::stoi(val_str),0,2);
        else if (key == "ONION_AMOUNT") onion_amount=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "ONION_SENSITIVITY") onion_sensitivity=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "ONION_LOW_PROTECT") onion_low_protect=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "ONION_TRANSIENT_PROTECT") onion_transient_protect=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "ECO_MODE") eco_mode=clamp(std::stoi(val_str),0,3);
        else if (key == "ECO_SLOT") eco_slot=clamp(std::stoi(val_str),0,7);
        else if (key == "ECO_PEER_WEIGHT") eco_peer_weight=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "ECO_PITCH_FOLLOW") eco_pitch_follow=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "OSC2_WAVE") osc2_wave=clamp(std::stoi(val_str),0,9);
        else if (key == "OSC2_FINE_CENTS") osc2_fine_cents=clamp(std::stof(val_str),-50.0f,50.0f);
        else if (key == "RING_MOD_MIX") ring_mod_mix=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "UNISON_WIDTH") unison_width=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "ANALOG_DRIFT") analog_drift=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "AUTO_MORPH_RATE") auto_morph_rate=clamp(std::stof(val_str),0.0f,8.0f);
        else if (key == "MORPH_CURVE") morph_curve=clamp(std::stoi(val_str),0,3);
        else if (key == "OSC_BALANCE") osc_balance=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "ONION_TILT_DB") onion_tilt_db=clamp(std::stof(val_str),-6.0f,6.0f);
        else if (key == "ONION_Q_FOCUS") onion_q_focus=clamp(std::stof(val_str),0.85f,4.5f);
        else if (key == "ONION_AIR_DB") onion_air_db=clamp(std::stof(val_str),-6.0f,6.0f);
        else if (key == "ONION_HARM_PROTECT") onion_harmonic_protect=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "PAT_ENABLED") pattern_enabled=(std::stoi(val_str)!=0);
        else if (key == "PAT_INDEX") pattern_index=clamp(std::stoi(val_str),0,7);
        else if (key == "PAT_STEPS") pattern_steps=clamp(std::stoi(val_str),1,32);
        else if (key == "PAT_DIV") pattern_division=clamp(std::stoi(val_str),0,5);
        else if (key == "PAT_QUANT") pattern_quantize=clamp(std::stof(val_str),0.0f,1.0f);
        else if (key == "PAT_GATE") pattern_gate=clamp(std::stof(val_str),0.1f,1.0f);
        else if (key == "PAT_TRANSPOSE") pattern_transpose=clamp(std::stoi(val_str),-12,12);
        else if (key == "SD_ENABLED") sample_deck_enabled = sd_parse_int(val_str, 0, 1, 0) != 0;
        else if (key == "SD_SLOT") sample_deck_trigger_slot = sd_parse_int(val_str, 0, kSampleDeckSlots - 1, 0);
        else if (key == "SD_BASE_NOTE") sample_deck_base_note = sd_parse_int(val_str, 0, 127, 60);
        else if (key == "SD_LEVEL") sample_deck_level = sd_parse_float(val_str, 0.0f, 2.0f, 1.0f);
        else if (key == "SD_ATTACK") sample_deck_attack = sd_parse_float(val_str, 0.0f, 0.1f, 0.002f);
        else if (key == "SD_RELEASE") sample_deck_release = sd_parse_float(val_str, 0.0f, 0.5f, 0.008f);
        else if (key == "SD_ONE_SHOT") sample_deck_one_shot = sd_parse_int(val_str, 0, 1, 1) != 0;
        else if (key == "SD_LOOP") sample_deck_loop = sd_parse_int(val_str, 0, 1, 0) != 0;
        else if (key.rfind("SD_MAP_", 0) == 0 && key.size() == 8) {
            const int s = key[7] - '0';
            if (s >= 0 && s < kSampleDeckSlots) {
                int parsed_count = 0;
                if (sd_parse_map(val_str, sample_deck_slices[static_cast<size_t>(s)], parsed_count))
                    sample_deck_slice_counts[static_cast<size_t>(s)] = parsed_count;
            }
        }
        else if (key.rfind("GEN_H",0)==0 && key.size()==6) {
            int h = key[5] - '1';
            if (h >= 0 && h < 8) gen_harmonics[static_cast<size_t>(h)] = clamp(std::stof(val_str), 0.0f, 1.0f);
        }
        else if (key.rfind("ONION_BAND_",0)==0) {
            int b = std::stoi(key.substr(11));
            if (b >= 0 && b < 24) onion_band_db[static_cast<size_t>(b)] = clamp(std::stof(val_str), -12.0f, 12.0f);
        }
        else if (key == "FILTER_MODE_A") filter_mode_a=std::stoi(val_str);
        else if (key == "FILTER_MODE_B") filter_mode_b=std::stoi(val_str);
        else if (key == "FILTER_CUTOFF_B") filter_cutoff_b_hz=std::stof(val_str);
        else if (key == "FILTER_RES_B") filter_resonance_b=std::stof(val_str);
        else if (key == "FILTER_DRIVE") filter_drive=std::stof(val_str);
        else if (key == "FILTER_WET") filter_wet=std::stof(val_str);
        else if (key == "FILTER_ROUTING") filter_routing=std::stoi(val_str);
        else if (key == "FILTER_SLOPE_A") filter_slope_a_24db=std::stoi(val_str)!=0;
        else if (key == "FILTER_SLOPE_B") filter_slope_b_24db=std::stoi(val_str)!=0;
        else if (key == "FILTER_KEYTRACK") filter_key_tracking=std::stof(val_str);
        else if (key.rfind("EQ",0)==0 && key.size()>3 && key[3]=='_') {
            int i=key[2]-'0'; if(i>=0&&i<4){ auto suffix=key.substr(4); if(suffix=="TYPE")eq_type[i]=std::stoi(val_str); else if(suffix=="FREQ")eq_frequency_hz[i]=std::stof(val_str); else if(suffix=="GAIN")eq_gain_db[i]=std::stof(val_str); else if(suffix=="Q")eq_q[i]=std::stof(val_str); }
        }
        else if (key == "EQ_BYPASS") eq_bypass=std::stoi(val_str)!=0;
        else if (key == "EQ_GAIN_COMP") eq_gain_compensation=std::stoi(val_str)!=0;
        else if (key == "LFO1_WAVE") lfo1_waveform=std::stoi(val_str);
        else if (key == "MOTION_CURVE") motion_curve=std::stof(val_str);
        else if (key == "MOD_LFO_CUTOFF") mod_lfo_cutoff=std::stof(val_str);
        else if (key == "MOD_LFO_RES") mod_lfo_resonance=std::stof(val_str);
        else if (key == "MOD_LFO_FM") mod_lfo_fm=std::stof(val_str);
        else if (key == "MOD_LFO_SUB") mod_lfo_sub_blend=std::stof(val_str);
        else if (key == "MOD_LFO_DRIVE") mod_lfo_drive=std::stof(val_str);
        else if (key == "MOD_LFO_EQ_FREQ") mod_lfo_eq_frequency=std::stof(val_str);
        else if (key == "MOD_LFO_EQ_GAIN") mod_lfo_eq_gain=std::stof(val_str);
        else if (key == "MOD_STATE_DIR_FILTER") mod_state_direction_filter=std::stof(val_str);
        else if (key == "MOD_STATE_FAST_FM") mod_state_fast_fm=std::stof(val_str);
        else if (key == "MOD_STATE_SLOW_BAL") mod_state_slow_balance=std::stof(val_str);
        else if (key == "MOD_STATE_SLOW_RESO") mod_state_slow_resonator=std::stof(val_str);
        else if (key == "MOD_AUDIO_ENV_DRIVE") mod_audio_envelope_drive=std::stof(val_str);
        else if (key == "MONO") mono_mode=std::stoi(val_str)!=0;
        else if (key == "LEGATO") legato=std::stoi(val_str)!=0;
        else if (key == "PORTAMENTO") portamento_seconds=std::stof(val_str);
        else if (key == "BEND_RANGE") pitch_bend_range=std::stof(val_str);
        else if (key == "VIBRATO") vibrato_depth_semitones=std::stof(val_str);
        else if (key == "VELOCITY_TONE") velocity_tone=std::stof(val_str);
        else if (key == "AFTERTOUCH_FILTER") aftertouch_filter=std::stof(val_str);
        else if (key == "AFTERTOUCH_DRIVE") aftertouch_drive=std::stof(val_str);
        else if(key=="SPACE_ENABLED")sound_space.enabled=std::stoi(val_str)!=0;
        else if(key=="SPACE_PITCH_BOUND")sound_space.pitch_bound_cents=std::stof(val_str);
        else if(key=="SPACE_HARM_BOUND")sound_space.harmonic_bound_cents=std::stof(val_str);
        else if(key=="SPACE_MODAL_BOUND")sound_space.modal_bound_cents=std::stof(val_str);
        else if(key=="SPACE_RATE")sound_space.movement_hz=std::stof(val_str);
        else if(key=="SPACE_ATTRACT")sound_space.attraction=std::stof(val_str);
        else if(key=="SPACE_RESIST")sound_space.resistance=std::stof(val_str);
        else if(key=="SPACE_REPEL")sound_space.repulsion=std::stof(val_str);
        else if(key=="SPACE_FREQ_FREEDOM")sound_space.frequency_freedom=std::stof(val_str);
        else if(key=="SPACE_ENERGY_WIDEN")sound_space.energy_widen=std::stof(val_str);
        else if(key=="SPACE_ATTACK")sound_space.attack_freedom=std::stof(val_str);
        else if(key=="SPACE_RELEASE")sound_space.release_relaxation=std::stof(val_str);
        else if(key=="SPACE_PITCH_MIX")sound_space.pitch_mix=std::stof(val_str);
        else if(key=="SPACE_HARM_MIX")sound_space.harmonic_mix=std::stof(val_str);
        else if(key=="SPACE_MODAL_MIX")sound_space.modal_mix=std::stof(val_str);
        else if(key=="SPACE_SPECTRAL_DB")sound_space.spectral_depth_db=std::stof(val_str);
        else if(key=="SPACE_PRIORITY")sound_space.spectral_priority=std::stof(val_str);
        else if(key=="SPACE_PHASE")sound_space.phase_offset_cycles=std::stof(val_str);
        else if(key=="SPACE_PHASE_COUPLE")sound_space.phase_coupling=std::stof(val_str);
        else if(key.rfind("SPACE_ROUTE",0)==0){int i=key[11]-'0';if(i>=0&&i<4){auto suffix=key.substr(13);if(suffix=="SOURCE")sound_space.routes[i].source=std::stoi(val_str);else if(suffix=="DEST")sound_space.routes[i].destination=std::stoi(val_str);else if(suffix=="DEPTH")sound_space.routes[i].depth=std::stof(val_str);}}
        else if(key=="TUBE_ENABLE")tube_rack.enabled=std::stoi(val_str)!=0;
        else if(key=="TUBE_PARALLEL")tube_rack.parallel=std::stoi(val_str)!=0;
        else if(key=="TUBE_SUPPLY")tube_rack.shared_supply=clamp(std::stof(val_str),0.0f,1.0f);
        else if(key=="TUBE_OUTPUT")tube_rack.output=clamp(std::stof(val_str),0.0f,1.0f);
        else if(key=="TUBE_ADAA")tube_rack.antialias=std::stoi(val_str)!=0;
        else if(key.size()>6 && key.rfind("TUBE",0)==0 && key[4]>='0' && key[4]<='3' && key[5]=='_'){
            auto& t=tube_rack.slots[static_cast<size_t>(key[4]-'0')];
            const auto f=key.substr(6);
            if(f=="ENABLE")t.enabled=std::stoi(val_str)!=0;
            else if(f=="FLAVOR")t.flavor=clamp(std::stoi(val_str),0,kTubeFlavorCount-1);
            else if(f=="DRIVE")t.drive=clamp(std::stof(val_str),0.0f,1.0f);
            else if(f=="BIAS")t.bias=clamp(std::stof(val_str),-1.0f,1.0f);
            else if(f=="LOAD")t.plate_load=clamp(std::stof(val_str),0.0f,1.0f);
            else if(f=="SAG")t.sag=clamp(std::stof(val_str),0.0f,1.0f);
            else if(f=="COUPLING")t.coupling=clamp(std::stof(val_str),0.0f,1.0f);
            else if(f=="MIX")t.mix=clamp(std::stof(val_str),0.0f,1.0f);
        }
        else if(key=="VOCAL_ENABLED")vocal_expression.enabled=std::stoi(val_str)!=0;
        else if(key=="VOCAL_CORRECTION")vocal_expression.correction_strength=std::stof(val_str);
        else if(key=="VOCAL_DRIFT")vocal_expression.drift_retention=std::stof(val_str);
        else if(key=="VOCAL_VIBRATO")vocal_expression.vibrato_retention=std::stof(val_str);
        else if(key=="VOCAL_TRANSITION")vocal_expression.transition=std::stof(val_str);
        else if(key=="VOCAL_FORMANT")vocal_expression.formant_repair=std::stof(val_str);
        else if(key=="VOCAL_RESIDUAL")vocal_expression.spectral_residual_mix=std::stof(val_str);
        else if(key=="VOCAL_CHARACTER")vocal_expression.character=std::stof(val_str);
        else if(key=="VOCAL_MIX")vocal_expression.mix=std::stof(val_str);
        else if(key=="VOCAL_SEQUENTIAL")vocal_expression.sequential_stage_mix=std::stof(val_str);
        else if(key=="VOCAL_APERIODIC_PROTECTION")vocal_expression.aperiodic_protection=std::stof(val_str);
        else if(key=="VOCAL_ARTICULATION")vocal_expression.target.articulation=std::stof(val_str);
        else if(key=="VOCAL_PORTAMENTO")vocal_expression.target.portamento=std::stof(val_str);
        else if(key=="VOCAL_TRANSITION_PRESERVATION")vocal_expression.target.transition_preservation=std::stof(val_str);
        else if(key=="VOCAL_TARGET_HYSTERESIS")vocal_expression.target.target_hysteresis=std::stof(val_str);
        else if(key=="VOCAL_ONSET_PROTECTION")vocal_expression.target.onset_protection=std::stof(val_str);
        else if(key=="VOCAL_DIRECTIONALITY")vocal_expression.target.directionality=std::stof(val_str);
        else if(key=="VOCAL_TUNING_BUILTIN"){vocal_expression.target.tuning.set_builtin(static_cast<VocalBuiltinTuning>(clamp(std::stoi(val_str),0,static_cast<int>(VocalBuiltinTuning::Count)-1)));}
        else if(key=="VOCAL_TUNING_ROOT")vocal_expression.target.tuning.root_cents=std::stof(val_str);
        else if(key=="VOCAL_TUNING_PERIOD")vocal_expression.target.tuning.period_cents=std::max(1.0f,std::stof(val_str));
        else if(key=="VOCAL_TUNING_COUNT")vocal_expression.target.tuning.degree_count=0;
        else if(key=="VOCAL_TUNING_LABEL"){vocal_expression.target.tuning.label.fill(0);std::strncpy(vocal_expression.target.tuning.label.data(),val_str.c_str(),vocal_expression.target.tuning.label.size()-1);}
        else if(key.rfind("VOCAL_DEGREE_",0)==0){float cents=0,gravity=1,up=1,down=1;int enabled=1;unsigned metadata=0;if(std::sscanf(val_str.c_str(),"%f,%f,%f,%f,%d,%u",&cents,&gravity,&up,&down,&enabled,&metadata)==6&&vocal_expression.target.tuning.add_degree_cents(cents,gravity,up,down)){vocal_expression.target.tuning.degrees[vocal_expression.target.tuning.degree_count-1].enabled=enabled!=0;vocal_expression.target.tuning.degrees[vocal_expression.target.tuning.degree_count-1].metadata=metadata;}
        }
    }
    return true;
}

PresetManager::PresetManager() {
    load_init_preset();
}

void PresetManager::set_macro(MacroId id, float val) {
    if (id >= 0 && id < NUM_MACROS) {
        current_.macros[id] = clamp(val, 0.0f, 1.0f);
    }
}

float PresetManager::get_macro(MacroId id) const {
    if (id >= 0 && id < NUM_MACROS) {
        return current_.macros[id];
    }
    return 0.0f;
}

void PresetManager::load_init_preset() {
    current_ = PresetData();
}

void PresetManager::load_preset(const PresetData& preset) {
    current_ = preset;
}

void PresetManager::set_preset_name(const std::string& name) {
    current_.name = name;
}

PresetData PresetManager::create_factory_lead() {
    PresetData p;
    p.name = "Savage Monolith Lead";
    p.macros[MACRO_CUTOFF] = 0.72f;
    p.macros[MACRO_RESONANCE] = 0.45f;
    p.macros[MACRO_DRIVE] = 0.55f;
    p.macros[MACRO_BODY] = 0.50f;
    p.macros[MACRO_DELAY] = 0.35f;
    p.macros[MACRO_SPACE] = 0.40f;
    p.macros[MACRO_MIC_BLEND] = 0.0f;
    p.macros[MACRO_CHARACTER] = 0.60f;
    p.synth_waveform = 0; // Saw
    p.osc_fm_amount = 0.25f;
    p.osc2_semi = 7;      // Perfect fifth modulator
    p.osc_hard_sync = true;
    p.state_resistance = 0.30f;
    p.state_repulsion = 0.45f;
    p.state_coupling = 0.40f;
    p.state_enabled = true;
    p.amp_attack = 0.008f;
    p.amp_decay = 0.200f;
    p.amp_sustain = 0.85f;
    p.amp_release = 0.300f;
    p.filter_env_amount = 0.65f;
    p.input_route_mode = 0;
    return p;
}

PresetData PresetManager::create_factory_bass() {
    PresetData p;
    p.name = "Sub Harmonic Beast";
    p.macros[MACRO_CUTOFF] = 0.38f;
    p.macros[MACRO_RESONANCE] = 0.30f;
    p.macros[MACRO_DRIVE] = 0.65f;
    p.macros[MACRO_BODY] = 0.70f;
    p.macros[MACRO_DELAY] = 0.0f;
    p.macros[MACRO_SPACE] = 0.15f;
    p.macros[MACRO_MIC_BLEND] = 0.0f;
    p.macros[MACRO_CHARACTER] = 0.70f;
    p.synth_waveform = 1; // Pulse
    p.sub_mix = 0.60f;
    p.osc_fm_amount = 0.10f;
    p.osc2_semi = -12;    // Sub octave modulator
    p.state_resistance = 0.60f; // Stiff history-dependent resistance
    p.state_repulsion = 0.50f;
    p.state_coupling = 0.20f;
    p.state_enabled = true;
    p.amp_attack = 0.002f;
    p.amp_decay = 0.350f;
    p.amp_sustain = 0.50f;
    p.amp_release = 0.150f;
    p.filter_env_amount = 0.40f;
    p.input_route_mode = 0;
    return p;
}

PresetData PresetManager::create_factory_stateful_bell() {
    PresetData p;
    p.name = "Chronofrequency Inharmonic Bell";
    p.macros[MACRO_CUTOFF] = 0.85f;
    p.macros[MACRO_RESONANCE] = 0.60f;
    p.macros[MACRO_DRIVE] = 0.20f;
    p.macros[MACRO_BODY] = 0.90f;
    p.macros[MACRO_DELAY] = 0.40f;
    p.macros[MACRO_SPACE] = 0.65f;
    p.macros[MACRO_MIC_BLEND] = 0.0f;
    p.macros[MACRO_CHARACTER] = 0.40f;
    p.synth_waveform = 3; // Sine carrier
    p.osc_fm_amount = 0.68f;
    p.osc2_semi = 19;     // Octave + fifth ratio
    p.osc_hard_sync = false;
    p.state_resistance = 0.25f;
    p.state_repulsion = 0.85f; // High negative gravity boundary repulsion
    p.state_coupling = 0.75f;  // Strong signed resonance coupling
    p.state_persistence = 0.80f; // Long macro acoustic memory
    p.state_enabled = true;
    p.amp_attack = 0.001f;
    p.amp_decay = 1.200f;
    p.amp_sustain = 0.10f;
    p.amp_release = 0.800f;
    p.filter_env_amount = 0.70f;
    p.input_route_mode = 0;
    return p;
}

PresetData PresetManager::create_factory_vocal_resonator() {
    PresetData p;
    p.name = "Live Vocal Resonator & Echo";
    p.macros[MACRO_CUTOFF] = 0.80f;
    p.macros[MACRO_RESONANCE] = 0.40f;
    p.macros[MACRO_DRIVE] = 0.40f;
    p.macros[MACRO_BODY] = 0.85f;
    p.macros[MACRO_DELAY] = 0.45f;
    p.macros[MACRO_SPACE] = 0.60f;
    p.macros[MACRO_MIC_BLEND] = 1.0f; // 100% live microphone
    p.macros[MACRO_CHARACTER] = 0.50f;
    p.state_resistance = 0.45f;
    p.state_repulsion = 0.40f;
    p.state_coupling = 0.50f;
    p.state_enabled = true;
    p.input_route_mode = 2; // External audio primary
    p.vocal_expression={true,.72f,.62f,.82f,.68f,.58f,.10f,.24f,.88f,.34f,.88f};
    return p;
}

PresetData PresetManager::create_factory_guitar_processor() {
    PresetData p;
    p.name = "Live Guitar Tube & Cab Chamber";
    p.macros[MACRO_CUTOFF] = 0.75f;
    p.macros[MACRO_RESONANCE] = 0.35f;
    p.macros[MACRO_DRIVE] = 0.70f;     // Warm screaming tube saturation
    p.macros[MACRO_BODY] = 0.80f;      // Heavy 4x12 cabinet acoustic presence
    p.macros[MACRO_DELAY] = 0.30f;
    p.macros[MACRO_SPACE] = 0.45f;
    p.macros[MACRO_MIC_BLEND] = 1.0f;
    p.macros[MACRO_CHARACTER] = 0.75f; // Dynamic cathode sag for pick touch sensitivity
    p.state_resistance = 0.50f;
    p.state_repulsion = 0.60f;
    p.state_coupling = 0.45f;
    p.state_enabled = true;
    p.input_route_mode = 2; // External guitar input
    return p;
}

PresetData PresetManager::create_monolith() {
    PresetData p = create_factory_bass(); p.name="MONOLITH";
    p.synth_waveform=3; p.fundamental_mix=0.72f; p.sub_mix=0.58f; p.sub_ratio_denominator=2;
    p.sub_saturation=0.22f; p.sub_envelope_amount=0.82f; p.character_level=0.30f;
    p.macros[MACRO_CUTOFF]=0.32f; p.macros[MACRO_DRIVE]=0.28f; p.macros[MACRO_BODY]=0.18f;
    p.filter_mode_a=0; p.filter_mode_b=0; p.filter_cutoff_b_hz=145.0f; p.filter_slope_a_24db=true;
    p.filter_routing=0; p.eq_type={{2,1,1,5}}; p.eq_frequency_hz={{48,180,720,6200}};
    p.eq_gain_db={{2.5f,-2.0f,1.0f,0}}; p.eq_q={{0.7f,1.0f,0.8f,0.7f}};
    p.state_resistance=0.72f; p.state_coupling=0.14f; p.mod_state_slow_balance=0.18f;
    p.sound_space.enabled=true;p.sound_space.harmonic_bound_cents=18;p.sound_space.harmonic_mix=.13f;p.sound_space.frequency_freedom=.85f;
    p.sound_space.spectral_depth_db=7.0f;p.sound_space.spectral_priority=.82f;p.sound_space.resistance=.78f;
    p.sound_space.routes[0]={2,1,.35f};p.macros[MACRO_DELAY]=0; p.macros[MACRO_SPACE]=0.05f; p.master_gain_db=-6.0f; return p;
}

PresetData PresetManager::create_feral_wobble() {
    PresetData p=create_factory_bass(); p.name="FERAL WOBBLE"; p.synth_waveform=0;
    p.fundamental_mix=0.28f; p.sub_mix=0.42f; p.sub_ratio_denominator=2; p.sub_saturation=0.40f;
    p.character_level=0.88f; p.filter_mode_a=0; p.filter_mode_b=2; p.filter_cutoff_b_hz=92.0f;
    p.filter_resonance_b=0.20f; p.filter_drive=0.62f; p.filter_routing=2; p.filter_slope_a_24db=true;
    p.lfo1_rate_hz=3.25f; p.lfo1_depth=1.0f; p.lfo1_waveform=1; p.motion_curve=0.58f;
    p.mod_lfo_cutoff=0.78f; p.mod_lfo_resonance=0.24f; p.mod_lfo_fm=0.36f;
    p.mod_lfo_sub_blend=-0.22f; p.mod_lfo_drive=0.24f; p.mod_lfo_eq_frequency=0.32f;
    p.mod_state_direction_filter=0.38f; p.mod_state_fast_fm=0.34f; p.mod_state_slow_balance=0.30f;
    p.mod_state_slow_resonator=0.24f; p.eq_type={{4,1,1,3}}; p.eq_frequency_hz={{28,170,1450,7200}};
    p.eq_gain_db={{0,-2.5f,3.5f,1.0f}}; p.eq_q={{0.7f,1.2f,1.5f,0.7f}};
    p.sound_space.enabled=true;p.sound_space.pitch_bound_cents=16;p.sound_space.harmonic_bound_cents=42;p.sound_space.modal_bound_cents=31;p.sound_space.movement_hz=2.1f;p.sound_space.attraction=.38f;p.sound_space.resistance=.48f;p.sound_space.repulsion=.72f;p.sound_space.harmonic_mix=.22f;p.sound_space.modal_mix=.16f;p.sound_space.phase_offset_cycles=.10f;p.sound_space.phase_coupling=.55f;p.sound_space.spectral_depth_db=5.0f;
    p.sound_space.routes[0]={0,1,.75f};p.sound_space.routes[1]={2,3,.50f};p.sound_space.routes[2]={4,6,.45f};p.master_gain_db=-9.0f; return p;
}

PresetData PresetManager::create_velvet_lead() {
    PresetData p=create_factory_lead(); p.name="VELVET LEAD"; p.synth_waveform=2;
    p.fundamental_mix=0.16f; p.sub_mix=0.08f; p.character_level=0.78f; p.mono_mode=true; p.legato=true;
    p.portamento_seconds=0.085f; p.pitch_bend_range=12.0f; p.vibrato_depth_semitones=0.28f;
    p.velocity_tone=0.42f; p.aftertouch_filter=0.55f; p.aftertouch_drive=0.26f;
    p.amp_attack=0.012f; p.amp_sustain=0.90f; p.amp_release=0.58f; p.osc_fm_amount=0.08f;
    p.osc_hard_sync=false; p.filter_mode_a=0; p.filter_mode_b=0; p.filter_cutoff_b_hz=7600.0f;
    p.filter_resonance_b=0.08f; p.filter_drive=0.18f; p.filter_slope_b_24db=true;
    p.eq_type={{4,1,1,3}}; p.eq_frequency_hz={{38,320,2100,7200}}; p.eq_gain_db={{0,-1.2f,2.2f,-1.5f}};
    p.eq_q={{0.7f,0.9f,0.8f,0.7f}}; p.state_resistance=0.42f; p.state_coupling=0.34f;
    p.mod_state_direction_filter=0.10f; p.mod_state_slow_resonator=0.16f; p.macros[MACRO_DRIVE]=0.38f;
    p.sound_space.enabled=true;p.sound_space.pitch_bound_cents=24;p.sound_space.harmonic_bound_cents=14;p.sound_space.modal_bound_cents=9;p.sound_space.movement_hz=.42f;p.sound_space.attraction=.82f;p.sound_space.resistance=.74f;p.sound_space.repulsion=.58f;p.sound_space.pitch_mix=.08f;p.sound_space.harmonic_mix=.10f;p.sound_space.modal_mix=.06f;p.sound_space.attack_freedom=.75f;p.sound_space.release_relaxation=.85f;
    p.sound_space.routes[0]={1,0,.72f};p.sound_space.routes[1]={5,0,.65f};p.sound_space.routes[2]={5,4,.35f};
    p.macros[MACRO_DELAY]=0.22f; p.macros[MACRO_SPACE]=0.20f; p.master_gain_db=-7.0f; return p;
}

PresetData PresetManager::create_sound_space(){
    PresetData p=create_factory_stateful_bell();p.name="SOUND SPACE";p.synth_waveform=3;p.fundamental_mix=.36f;p.sub_mix=.18f;p.character_level=.48f;p.osc_fm_amount=.10f;
    p.sound_space.enabled=true;p.sound_space.pitch_bound_cents=19;p.sound_space.harmonic_bound_cents=58;p.sound_space.modal_bound_cents=44;p.sound_space.movement_hz=.73f;p.sound_space.attraction=.61f;p.sound_space.resistance=.59f;p.sound_space.repulsion=.68f;p.sound_space.frequency_freedom=.88f;p.sound_space.energy_widen=.55f;p.sound_space.attack_freedom=.42f;p.sound_space.release_relaxation=.72f;p.sound_space.pitch_mix=.09f;p.sound_space.harmonic_mix=.20f;p.sound_space.modal_mix=.18f;p.sound_space.spectral_depth_db=8.5f;p.sound_space.spectral_priority=.66f;p.sound_space.phase_offset_cycles=.08f;p.sound_space.phase_coupling=.46f;
    p.sound_space.routes[0]={0,1,.55f};p.sound_space.routes[1]={3,2,.62f};p.sound_space.routes[2]={2,5,.48f};p.sound_space.routes[3]={5,6,.72f};
    p.lfo1_rate_hz=.37f;p.lfo1_depth=1.0f;p.master_gain_db=-9.0f;return p;
}


PresetData PresetManager::create_tube_foundry() {
    PresetData p=create_factory_lead();
    p.name="TUBE FOUNDRY";
    p.tube_rack.enabled=true;
    p.tube_rack.slots[0].flavor=0;  // 12AX7: input
    p.tube_rack.slots[1].flavor=8;  // EF86: asymmetric texture
    p.tube_rack.slots[2].flavor=11; // EL84: lively gain
    p.tube_rack.slots[3].flavor=13; // KT88: output headroom
    p.tube_rack.shared_supply=0.62f;
    p.tube_rack.slots[1].bias=-0.22f;
    p.tube_rack.slots[2].drive=0.42f;
    p.macros[MACRO_DRIVE]=0.48f;
    p.mod_lfo_drive=0.28f;
    p.lfo1_depth=0.85f;
    p.lfo_tempo_sync=true;p.tempo_bpm=122.0f;p.lfo_subdivision=6;
    p.lfo_follow_host_tempo=true;p.lfo_groove=.10f;
    p.performance_drift=.30f;p.performance_fracture=.42f;
    p.amp_attack=0.010f;p.amp_sustain=0.67f;p.amp_release=0.38f;
    p.master_gain_db=-4.5f;
    return p;
}

PresetData PresetManager::create_clockwork_sub() {
    PresetData p=create_feral_wobble();
    p.name="CLOCKWORK SUB";
    p.tube_rack.enabled=true;p.tube_rack.parallel=true;
    p.tube_rack.slots[0].flavor=9;  // 6V6
    p.tube_rack.slots[1].flavor=3;  // 12AU7
    p.tube_rack.slots[2].flavor=12; // EL34
    p.tube_rack.slots[3].flavor=10; // 6L6GC
    p.tube_rack.shared_supply=0.70f;
    p.tube_rack.slots[2].bias=0.30f;
    p.lfo_tempo_sync=true;p.tempo_bpm=105.0f;p.lfo_subdivision=5;
    p.lfo_follow_host_tempo=true;p.lfo_groove=.52f;
    p.performance_drift=.78f;p.performance_fracture=.55f;
    p.mod_lfo_cutoff=0.64f;p.mod_lfo_fm=0.26f;
    p.amp_sustain=0.80f;p.amp_release=0.20f;
    p.master_gain_db=-10.0f;
    return p;
}

PresetData PresetManager::create_glass_chamber() {
    PresetData p=create_sound_space();
    p.name="GLASS CHAMBER";
    p.tube_rack.enabled=true;
    p.tube_rack.slots[0].flavor=7;  // 6DJ8
    p.tube_rack.slots[1].flavor=4;  // 5751
    p.tube_rack.slots[2].flavor=6;  // 6SN7
    p.tube_rack.slots[3].flavor=13; // KT88
    p.tube_rack.shared_supply=0.28f;
    for(auto& t:p.tube_rack.slots){t.drive=.28f;t.mix=.60f;}
    p.tube_rack.output=0.72f;
    p.lfo_tempo_sync=true;p.tempo_bpm=76.0f;p.lfo_subdivision=2;
    p.lfo_follow_host_tempo=true;p.lfo_groove=.24f;
    p.performance_drift=.66f;p.performance_fracture=.16f;
    p.amp_attack=.085f;p.amp_sustain=.64f;p.amp_release=2.6f;
    p.filter_attack=.22f;p.filter_release=1.8f;
    p.master_gain_db=-1.5f;
    return p;
}

std::string PresetData::serialize_deck_maps() const {
    std::ostringstream oss;
    for (int s = 0; s < kSampleDeckSlots; ++s) {
        const int count = sample_deck_slice_counts[static_cast<size_t>(s)];
        if (count <= 0) continue;
        oss << "\nSD_MAP_" << s << "=";
        for (int i = 0; i < count; ++i) {
            if (i) oss << ",";
            const auto& sl = sample_deck_slices[static_cast<size_t>(s)][static_cast<size_t>(i)];
            oss << sl.start_frame << ":" << sl.end_frame;
        }
    }
    return oss.str();
}

void PresetData::apply_deck_maps(const char* text, size_t len) {
    // Reset to neutral first: absent maps behave like pre-deck patches.
    sample_deck_slice_counts.fill(0);
    for (auto& slot : sample_deck_slices)
        for (auto& sl : slot) sl = SampleSlice{};
    if (text == nullptr) return;
    size_t pos = 0;
    while (pos < len) {
        size_t eol = pos;
        while (eol < len && text[eol] != '\n') ++eol;
        // Line grammar: SD_MAP_<slot>=start:stop,...  (allocation-free scan;
        // any malformed pair rejects that whole line's map, never a partial
        // silent slice set).
        constexpr size_t kPrefix = 7; // "SD_MAP_"
        if (eol - pos > kPrefix + 2 &&
            std::memcmp(text + pos, "SD_MAP_", kPrefix) == 0 &&
            text[pos + kPrefix] >= '0' && text[pos + kPrefix] < '0' + kSampleDeckSlots &&
            text[pos + kPrefix + 1] == '=') {
            const int slot = text[pos + kPrefix] - '0';
            std::array<SampleSlice, kSampleDeckSlices> parsed{};
            int n = 0;
            bool ok = true;
            size_t q = pos + kPrefix + 2;
            while (q < eol && ok) {
                if (n >= kSampleDeckSlices) { ok = false; break; }
                std::uint32_t vals[2] = {0u, 0u};
                for (int part = 0; part < 2 && ok; ++part) {
                    std::uint32_t v = 0;
                    bool any = false;
                    while (q < eol && text[q] >= '0' && text[q] <= '9') {
                        v = v * 10u + static_cast<std::uint32_t>(text[q] - '0');
                        if (v > kSampleSlotMaxFrames) { ok = false; break; }
                        any = true;
                        ++q;
                    }
                    if (!any) ok = false;
                    vals[part] = v;
                    if (ok && part == 0) {
                        if (q >= eol || text[q] != ':') ok = false;
                        else ++q;
                    }
                }
                if (!ok) break;
                if (vals[0] >= vals[1]) { ok = false; break; }
                parsed[static_cast<size_t>(n)].start_frame = vals[0];
                parsed[static_cast<size_t>(n)].end_frame = vals[1];
                ++n;
                if (q < eol) {
                    if (text[q] != ',') { ok = false; break; }
                    ++q;
                }
            }
            if (ok && n > 0) {
                for (int i = 0; i < n; ++i)
                    sample_deck_slices[static_cast<size_t>(slot)][static_cast<size_t>(i)] = parsed[static_cast<size_t>(i)];
                sample_deck_slice_counts[static_cast<size_t>(slot)] = n;
            }
        }
        pos = eol + 1;
    }
}

} // namespace monkeys_ear
