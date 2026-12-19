// ME02 state-envelope recall proof, runnable on any host (Termux/Linux
// included). Earlier waves could only claim the v11 envelope round trip
// through the Windows VST3 host probes; this probe drives the REAL
// write_plugin_state / read_plugin_state codec from vst3_entry.cpp directly,
// so migration, corruption, and side-channel claims execute locally.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "vst3/vst3_entry.cpp"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {

class MemoryStream final : public IBStream {
public:
    std::vector<uint8_t> bytes;
    size_t pos = 0;
    uint32 refs = 1;
    tresult SMTG_STDCALL queryInterface(const TUID, void** obj) override { *obj = nullptr; return kResultFalse; }
    uint32 SMTG_STDCALL addRef() override { return ++refs; }
    uint32 SMTG_STDCALL release() override { return --refs; }
    tresult SMTG_STDCALL read(void* dst, int32 n, int32* done) override {
        size_t count = std::min<size_t>(n, bytes.size() - std::min(pos, bytes.size()));
        memcpy(dst, bytes.data() + pos, count);
        pos += count;
        if (done) *done = static_cast<int32>(count);
        return count == static_cast<size_t>(n) ? kResultOk : kResultFalse;
    }
    tresult SMTG_STDCALL write(void* src, int32 n, int32* done) override {
        if (pos + static_cast<size_t>(n) > bytes.size()) bytes.resize(pos + n);
        memcpy(bytes.data() + pos, src, n);
        pos += n;
        if (done) *done = n;
        return kResultOk;
    }
    tresult SMTG_STDCALL seek(int64 p, int32 mode, int64* result) override {
        int64 base = mode == kIBSeekCur ? static_cast<int64>(pos)
                  : (mode == kIBSeekEnd ? static_cast<int64>(bytes.size()) : 0);
        pos = static_cast<size_t>(std::max<int64>(0, base + p));
        if (result) *result = pos;
        return kResultOk;
    }
    tresult SMTG_STDCALL tell(int64* p) override { if (p) *p = pos; return kResultOk; }
};

const std::string kGrowth =
    "G1,23,9,1,0,0,0,0,0.7071,0.7071,0,1,1,0,1,0,2,2,-0.7071,0.7071,0,3,3,-1,0,0,4,4,-0.7071,-0.7071,0,5,5,0,-1,0,6,6,0.7071,-0.7071,0,7,7,1.1,0,0.3,0,0";
const std::string kMaps = "\nSD_MAP_2=0:256,256:700\nSD_MAP_7=10:20\n";

void test_round_trip_fresh_object() {
    std::printf("[TEST] fresh-object write/read round trip... ");
    auto a = std::make_shared<SharedPluginState>(false);
    for (int i = 0; i < kNumParams; ++i) {
        const float v = static_cast<float>((i * 37) % 101) / 100.0f;
        a->params[i].store(v);
    }
    a->params[172].store(0.9f); // physical sustain: must NOT round trip
    a->stage_growth_snapshot(kGrowth, true);
    a->stage_deck_maps(kMaps);

    MemoryStream out;
    assert(write_plugin_state(&out, a) == kResultOk);
    assert(out.bytes.size() ==
           monkeys_ear::ui::state_size::stream(kGrowth.size(), kMaps.size()));

    auto b = std::make_shared<SharedPluginState>(false);
    out.pos = 0;
    assert(read_plugin_state(&out, b) == kResultOk);
    for (int i = 0; i < kNumParams; ++i) {
        const float expect = i == 172 ? 0.0f
            : static_cast<float>((i * 37) % 101) / 100.0f;
        assert(b->params[i].load() == expect);
    }
    assert(b->read_growth_snapshot() == kGrowth);
    assert(b->read_deck_maps() == kMaps);
    std::printf("PASS\n");
}

void test_v10_migration_defaults() {
    std::printf("[TEST] v10 stream migrates: new params neutral, channels intact... ");
    MemoryStream v10;
    auto push32 = [&](uint32 v) {
        for (int b = 0; b < 4; ++b) v10.bytes.push_back(static_cast<uint8_t>((v >> (8 * b)) & 0xFFu));
    };
    push32(kStateMagic);
    push32(10u);  // pre-deck-map schema
    push32(259u); // pre-deck-map param count
    for (uint32 i = 0; i < 259u; ++i) {
        const float v = static_cast<float>(i % 97) / 100.0f;
        const uint32 bits = std::bit_cast<uint32_t>(v);
        push32(bits);
    }
    v10.bytes.push_back(1u); // growth channel present
    push32(static_cast<uint32_t>(kGrowth.size()));
    for (char c : kGrowth) v10.bytes.push_back(static_cast<uint8_t>(c));
    // v10 has no deck-map channel.

    auto s = std::make_shared<SharedPluginState>(false);
    v10.pos = 0;
    assert(read_plugin_state(&v10, s) == kResultOk);
    for (uint32 i = 0; i < 259u; ++i) {
        // Sustain (172) is ephemeral: recall never restores a pressed pedal.
        const float expect = i == 172u ? 0.0f : static_cast<float>(i % 97) / 100.0f;
        assert(s->params[i].load() == expect);
    }
    for (int id = monkeys_ear::kSampleDeckParamFirst; id <= monkeys_ear::kSampleDeckParamLast; ++id) {
        const float expect = monkeys_ear::sd_param::encode(monkeys_ear::PresetData{}, id);
        assert(s->params[id].load() == expect);
    }
    assert(s->read_growth_snapshot() == kGrowth);
    assert(s->read_deck_maps().empty()); // pre-v11 recall neutralizes maps
    std::printf("PASS\n");
}

void test_corrupt_no_partial_state() {
    std::printf("[TEST] corrupt streams reject with no partial state... ");
    auto seed = std::make_shared<SharedPluginState>(false);
    MemoryStream good;
    for (int i = 0; i < kNumParams; ++i) seed->params[i].store(0.125f);
    seed->stage_growth_snapshot(kGrowth, true);
    seed->stage_deck_maps(kMaps);
    assert(write_plugin_state(&good, seed) == kResultOk);

    const auto try_corrupt = [&](const char* what, std::vector<uint8_t> bytes, bool reject) {
        auto s = std::make_shared<SharedPluginState>(false);
        for (int i = 0; i < kNumParams; ++i) s->params[i].store(0.125f);
        s->stage_growth_snapshot(kGrowth, true);
        s->stage_deck_maps(kMaps);
        MemoryStream in;
        in.bytes = std::move(bytes);
        const tresult r = read_plugin_state(&in, s);
        if (reject) assert(r != kResultOk);
        else assert(r == kResultOk);
        for (int i = 0; i < kNumParams; ++i) {
            const float expect = (!reject && i == 172) ? 0.0f : 0.125f;
            assert(s->params[i].load() == expect);
        }
        if (reject) {
            assert(s->read_growth_snapshot() == kGrowth);
            assert(s->read_deck_maps() == kMaps);
        }
        std::printf("%s ", what);
    };

    { auto b = good.bytes; b[0] ^= 0xFF; try_corrupt("bad-magic", std::move(b), true); }
    { auto b = good.bytes; b[4] = 12; b[5] = b[6] = b[7] = 0; try_corrupt("future-version", std::move(b), true); }
    { auto b = good.bytes; b[8] = 0xFF; b[9] = 0xFF; b[10] = 0; b[11] = 0; try_corrupt("oversize-count", std::move(b), true); }
    { auto b = good.bytes; b.resize(monkeys_ear::ui::state_size::kHeaderBytes + 100 * 4);
      try_corrupt("truncated-params", std::move(b), true); }
    { auto b = good.bytes;
      const size_t grow = monkeys_ear::ui::state_size::kHeaderBytes + kNumParams * 4;
      b[grow] = 1; b[grow + 1] = 100; b[grow + 2] = b[grow + 3] = b[grow + 4] = 0;
      b.resize(grow + monkeys_ear::ui::state_size::kChannelHeaderBytes);
      try_corrupt("truncated-growth", std::move(b), true); }
    { auto b = good.bytes;
      const size_t maps = monkeys_ear::ui::state_size::kHeaderBytes + kNumParams * 4
                        + monkeys_ear::ui::state_size::kChannelHeaderBytes + kGrowth.size();
      b[maps] = 1; b[maps + 1] = 100; b[maps + 2] = b[maps + 3] = b[maps + 4] = 0;
      b.resize(maps + monkeys_ear::ui::state_size::kChannelHeaderBytes);
      try_corrupt("truncated-maps", std::move(b), true); }
    { auto b = good.bytes;
      const size_t grow = monkeys_ear::ui::state_size::kHeaderBytes + kNumParams * 4;
      b[grow] = 1;
      const uint32_t oversize = 20000u;
      std::memcpy(b.data() + grow + 1, &oversize, 4);
      b.resize(grow + monkeys_ear::ui::state_size::kChannelHeaderBytes);
      try_corrupt("oversize-channel", std::move(b), true); }
    std::printf("- PASS\n");
}

void test_nonfinite_sanitize_policy() {
    std::printf("[TEST] non-finite params sanitize to neutral... ");
    auto s = std::make_shared<SharedPluginState>(false);
    MemoryStream out;
    for (int i = 0; i < kNumParams; ++i) s->params[i].store(0.75f);
    s->params[5].store(std::nanf(""));
    // write_plugin_state sanitizes hostile values before they reach a host.
    assert(write_plugin_state(&out, s) == kResultOk);
    out.pos = 0;
    auto b = std::make_shared<SharedPluginState>(false);
    assert(read_plugin_state(&out, b) == kResultOk);
    assert(b->params[5].load() == 0.0f);
    assert(b->params[6].load() == 0.75f);
    std::printf("PASS\n");
}

void test_sustain_ephemeral() {
    std::printf("[TEST] pedal state is ephemeral across recall... ");
    auto s = std::make_shared<SharedPluginState>(false);
    MemoryStream out;
    s->params[172].store(1.0f);
    assert(write_plugin_state(&out, s) == kResultOk);
    out.pos = 0;
    auto b = std::make_shared<SharedPluginState>(false);
    b->params[172].store(1.0f);
    assert(read_plugin_state(&out, b) == kResultOk);
    assert(b->params[172].load() == 0.0f);
    std::printf("PASS\n");
}

} // namespace

int main() {
    test_round_trip_fresh_object();
    test_v10_migration_defaults();
    test_corrupt_no_partial_state();
    test_nonfinite_sanitize_policy();
    test_sustain_ephemeral();
    std::printf("state envelope probes passed\n");
    return 0;
}
