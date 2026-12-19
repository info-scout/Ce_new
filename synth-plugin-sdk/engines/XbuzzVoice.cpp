// XbuzzVoice.cpp — XBUZZ v5.2, PolySynth SDK 1.1.0 (Tracker CE)

#include "XbuzzDsp.h"
#include "PolySynth/sdk/SynthVoiceSDK.h"
#include "psyn/psyn_cpp_bridge.h"

#include <cstring>
#include <optional>
#include <span>
#include <vector>

namespace polysynth {
namespace {

// ─── Formatters ─────────────────────────────────────────────────────────────

static auto asymFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    return fmt::format("{:+.0f}%", v * 100.0f);
};

static auto onFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    return std::lround(v) > 0 ? "On" : "Off";
};

static auto octFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    return std::lround(v) > 0 ? "\u22122" : "\u22121";
};

static auto noiseFiltFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    if (std::abs(v) < 0.01f) return "Off";
    if (v > 0.0f) return fmt::format("HP {:.0f}%", v * 100.0f);
    return fmt::format("LP {:.0f}%", -v * 100.0f);
};

static auto serParFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    if (v < 0.01f) return "Serial";
    if (v > 0.99f) return "Parallel";
    return fmt::format("S/P {:.0f}", v * 100.0f);
};

static auto modeFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    static const char* names[] = {
        "Xfade","Fold","Anlg","Digi","XOR",
        "Cmp","Add","Sub","AM","Het",
        "Ring","Wf","Abs","S&H","Min","AND","OR"
    };
    int i = std::clamp((int)std::lround(v), 0, 16);
    return names[i];
};

static auto drvFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    static const char* names[] = {
        "Soft","Asym","Fold","Tanh","Sag","A/B",
        "Clip","Dio","Fuzz","Rect","Sin",
        "Exc","Plat","Dia","Bit","Red"
    };
    int i = std::clamp((int)std::lround(v), 0, 15);
    return names[i];
};

static auto shpFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    static const char* names[] = {
        "Tanh","Fold","Clip","Morph",
        "Soft","Sin","Plat","Dia","Exc","Fuzz","Dio"
    };
    int i = std::clamp((int)std::lround(v), 0, 10);
    return names[i];
};

static auto normFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    static const char* names[] = {
        "Off","\u221aQ","1/Q","log","lin","drv"
    };
    int i = std::clamp((int)std::lround(v), 0, 5);
    return names[i];
};

static auto detuneFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    return fmt::format("{:+.0f} c", v);
};

// ── NEW: Filter type formatter ──
static auto typeFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    static const char* n[] = {"SVF","Lad","Comb","Form"};
    return n[std::clamp((int)std::lround(v), 0, 3)];
};

// ── NEW: Context-sensitive F1 Mode ──
static auto f1ModeFmt = [](const Patch& p, Patch::paramvalue_t v) -> std::string {
    float t = p.getParamValue((int)xbuzz::XzParam::kF1Type).value_or(0.f);
    int type = (int)std::lround(t);
    switch (type) {
        case 0: { static const char* n[]={"LP","BP","HP","Pk","Nch"};
                  return n[std::clamp((int)std::lround(v),0,4)]; }
        case 1: { static const char* n[]={"LP","BP","HP"};
                  return n[std::clamp((int)std::lround(v),0,2)]; }
        case 2: { static const char* n[]={"Add","Wet","Inv"};
                  return n[std::clamp((int)std::lround(v),0,2)]; }
        case 3: { static const char* n[]={"LP","Form","HP"};
                  return n[std::clamp((int)std::lround(v),0,2)]; }
        default: return "?";
    }
};

// ── NEW: Context-sensitive F2 Mode ──
static auto f2ModeFmt = [](const Patch& p, Patch::paramvalue_t v) -> std::string {
    float t = p.getParamValue((int)xbuzz::XzParam::kF2Type).value_or(0.f);
    int type = (int)std::lround(t);
    switch (type) {
        case 0: { static const char* n[]={"LP","BP","HP","Pk","Nch"};
                  return n[std::clamp((int)std::lround(v),0,4)]; }
        case 1: { static const char* n[]={"LP","BP","HP"};
                  return n[std::clamp((int)std::lround(v),0,2)]; }
        case 2: { static const char* n[]={"Add","Wet","Inv"};
                  return n[std::clamp((int)std::lround(v),0,2)]; }
        case 3: { static const char* n[]={"LP","Form","HP"};
                  return n[std::clamp((int)std::lround(v),0,2)]; }
        default: return "?";
    }
};

// ── NEW: Context-sensitive F1 Slope ──
static auto f1SlopeFmt = [](const Patch& p, Patch::paramvalue_t v) -> std::string {
    float t = p.getParamValue((int)xbuzz::XzParam::kF1Type).value_or(0.f);
    int type = (int)std::lround(t);
    if (type == 0) {
        float m = p.getParamValue((int)xbuzz::XzParam::kF1Mode).value_or(0.f);
        if ((int)std::lround(m) >= 3)
            return fmt::format("{:.0f}%", v / 7.f * 100.f);
        static const char* n[]={"6","12","18","24","30","36","42","48"};
        return fmt::format("{}dB", n[std::clamp((int)std::lround(v),0,7)]);
    }
    if (type == 1) {
        static const char* n[]={"6","12","18","24"};
        return fmt::format("{}dB", n[std::clamp((int)std::lround(v),0,3)]);
    }
    if (type == 2)
        return fmt::format("{}-pole", (int)std::lround(v)+1);
    return fmt::format("Morph {:.0f}%", (v+1.f)/8.f*100.f);
};

// ── NEW: Context-sensitive F2 Slope ──
static auto f2SlopeFmt = [](const Patch& p, Patch::paramvalue_t v) -> std::string {
    float t = p.getParamValue((int)xbuzz::XzParam::kF2Type).value_or(0.f);
    int type = (int)std::lround(t);
    if (type == 0) {
        float m = p.getParamValue((int)xbuzz::XzParam::kF2Mode).value_or(0.f);
        if ((int)std::lround(m) >= 3)
            return fmt::format("{:.0f}%", v / 7.f * 100.f);
        static const char* n[]={"6","12","18","24","30","36","42","48"};
        return fmt::format("{}dB", n[std::clamp((int)std::lround(v),0,7)]);
    }
    if (type == 1) {
        static const char* n[]={"6","12","18","24"};
        return fmt::format("{}dB", n[std::clamp((int)std::lround(v),0,3)]);
    }
    if (type == 2)
        return fmt::format("{}-pole", (int)std::lround(v)+1);
    return fmt::format("Morph {:.0f}%", (v+1.f)/8.f*100.f);
};

// ── NEW: Context-sensitive F1 Band ──
static auto f1BandFmt = [](const Patch& p, Patch::paramvalue_t v) -> std::string {
    float t = p.getParamValue((int)xbuzz::XzParam::kF1Type).value_or(0.f);
    int type = (int)std::lround(t);
    if (type == 0) {
        float m = p.getParamValue((int)xbuzz::XzParam::kF1Mode).value_or(0.f);
        if ((int)std::lround(m) >= 3)
            return fmt::format("Wet {:.0f}%", v * 100.f);
        return fmt::format("+BP {:.0f}%", v * 100.f);
    }
    if (type == 3)
        return fmt::format("{} band{}", 1+(int)(v*2.f+0.5f), v > 0.7f ? "s" : "");
    return fmt::format("Wet {:.0f}%", v * 100.f);
};

// ── NEW: Context-sensitive F2 Band ──
static auto f2BandFmt = [](const Patch& p, Patch::paramvalue_t v) -> std::string {
    float t = p.getParamValue((int)xbuzz::XzParam::kF2Type).value_or(0.f);
    int type = (int)std::lround(t);
    if (type == 0) {
        float m = p.getParamValue((int)xbuzz::XzParam::kF2Mode).value_or(0.f);
        if ((int)std::lround(m) >= 3)
            return fmt::format("Wet {:.0f}%", v * 100.f);
        return fmt::format("+BP {:.0f}%", v * 100.f);
    }
    if (type == 3)
        return fmt::format("{} band{}", 1+(int)(v*2.f+0.5f), v > 0.7f ? "s" : "");
    return fmt::format("Wet {:.0f}%", v * 100.f);
};

// ── NEW: F4 Mode ──
static auto f4ModeFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    static const char* n[] = {"LP","HP","Hi Shlf","Lo Shlf"};
    return n[std::clamp((int)std::lround(v), 0, 3)];
};

// ── UPDATED: F3 Res (correct dB) ──
static auto f3ResFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    if (std::abs(v) < 0.01f) return "Off";
    return fmt::format("{:+.1f} dB", v * 3.6f);
};

static auto modDstFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    int i = std::clamp((int)std::lround(v), 0, xbuzz::NUM_PARAMS - 1);
    return xbuzz::kNames[i];
};

static auto modSrcFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    int i = std::clamp((int)std::lround(v), 0, 26);
    return xbuzz::kSrcNames[i];
};

static auto clkDivFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    float ratio = xbuzz::fastPow2(v);
    if (std::abs(ratio - std::round(ratio)) < 0.01f)
        return fmt::format("1/{}", (int)std::lround(ratio));
    return fmt::format("1/{:.2f}", ratio);
};

static auto lfoWaveFmt = [](const Patch&, Patch::paramvalue_t v) -> std::string {
    static const char* names[] = { "Sine","Tri","Saw","Sq" };
    int i = std::clamp((int)std::lround(v), 0, 3);
    return names[i];
};

} // anonymous namespace

// ─── Voice Class ────────────────────────────────────────────────────────────

class XzVoice : public sdk::CustomSynthVoice<XzVoice, xbuzz::XzParam> {
public:
    xbuzz::Xbuzz dsp;

    XzVoice() = default;

    bool isActive() final { return dsp.isActive(); }

    void tickIdle(const InstrumentVoiceContext& /*ctx*/) final
    {
    }

    void onNoteOn(const InstrumentVoiceContext&, note_t note,
                  float velocity, bool) final
    {
        dsp.noteOn(static_cast<float>(note), velocity);
    }

    void onNoteOff(const InstrumentVoiceContext&, note_t) final
    {
        dsp.noteOff();
    }

    void renderVoiceAudio(const InstrumentVoiceContext&,
                          AudioBufferStereoRef outputBuffer)
    {
        auto& out = outputBuffer[0];
        auto frames = static_cast<unsigned>(out.size());
        dsp.render(out.data(), frames,
                   pitchBendSemitones, sdk::kSampleRate);
        if (outputBuffer.size() > 1)
            std::memcpy(outputBuffer[1].data(), out.data(),
                        frames * sizeof(float));
    }

    void renderVoiceAudio(const InstrumentVoiceContext& ctx,
                          std::optional<AudioBufferStereoRef>,
                          AudioBufferStereoRef outputBuffer,
                          std::span<AudioBufferRef>)
    {
        renderVoiceAudio(ctx, outputBuffer);
    }

    static void createMetadata(const Patch&, Patch::Metadata&);
};

// ─── Param Setter Macro ─────────────────────────────────────────────────────

#define S(P) [](XzVoice& v, Patch::optional_paramvalue_t x) { \
    if (x) v.dsp.set(static_cast<int>(P), *x); }

// ─── createMetadata ─────────────────────────────────────────────────────────

void XzVoice::createMetadata(const Patch&, Patch::Metadata& metadata)
{
    metadata.outputChannels = Patch::Metadata::OutputChannels::kMono;
    metadata.params.resize(xbuzz::NUM_PARAMS);
    if (paramHandlers.empty())
        paramHandlers.resize(xbuzz::NUM_PARAMS);

    sdk::ParamHelper<XzVoice> helper(metadata, paramHandlers);
    auto& H = helper;
    auto pct = sdk::createPercentFormatter();
    auto time = sdk::createTimeFormatter();
    auto freq = sdk::createFrequencyFormatter();
    auto semitones = sdk::createSemitoneFormatter();

    using P = xbuzz::XzParam;

    // ── Section A: Osc1 (0–7) ──
    H.addParam((int)P::kO1Shape,
        Patch::Metadata::Param{
            .displayName = "Shape 1", .defaultValue = 0.66f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kO1Shape));
    H.addParam((int)P::kO1Asym,
        Patch::Metadata::Param{
            .displayName = "Asym 1", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = asymFmt },
        S(P::kO1Asym));
    H.addParam((int)P::kO1Vol,
        Patch::Metadata::Param{
            .displayName = "Vol 1", .defaultValue = 1.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kO1Vol));
    H.addParam((int)P::kO1ShpT,
        Patch::Metadata::Param{
            .displayName = "Shp T 1", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 10.f,
            .isEnum = true, .valueFormatter = shpFmt },
        S(P::kO1ShpT));
    H.addParam((int)P::kO1ShpAmt,
        Patch::Metadata::Param{
            .displayName = "Shp Amt 1", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kO1ShpAmt));
    H.addParam((int)P::kO1PdSrc,
        Patch::Metadata::Param{
            .displayName = "PD Src 1", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 26.f,
            .isEnum = true, .valueFormatter = modSrcFmt },
        S(P::kO1PdSrc));
    H.addParam((int)P::kO1PdAmt,
        Patch::Metadata::Param{
            .displayName = "PD Amt 1", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kO1PdAmt));
    H.addParam((int)P::kO1PdAsym,
        Patch::Metadata::Param{
            .displayName = "PD Asym 1", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = asymFmt },
        S(P::kO1PdAsym));

    // ── Section B: Osc2 (8–15) ──
    H.addParam((int)P::kO2Shape,
        Patch::Metadata::Param{
            .displayName = "Shape 2", .defaultValue = 0.66f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kO2Shape));
    H.addParam((int)P::kO2Asym,
        Patch::Metadata::Param{
            .displayName = "Asym 2", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = asymFmt },
        S(P::kO2Asym));
    H.addParam((int)P::kO2Vol,
        Patch::Metadata::Param{
            .displayName = "Vol 2", .defaultValue = 1.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kO2Vol));
    H.addParam((int)P::kO2ShpT,
        Patch::Metadata::Param{
            .displayName = "Shp T 2", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 10.f,
            .isEnum = true, .valueFormatter = shpFmt },
        S(P::kO2ShpT));
    H.addParam((int)P::kO2ShpAmt,
        Patch::Metadata::Param{
            .displayName = "Shp Amt 2", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kO2ShpAmt));
    H.addParam((int)P::kO2PdSrc,
        Patch::Metadata::Param{
            .displayName = "PD Src 2", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 26.f,
            .isEnum = true, .valueFormatter = modSrcFmt },
        S(P::kO2PdSrc));
    H.addParam((int)P::kO2PdAmt,
        Patch::Metadata::Param{
            .displayName = "PD Amt 2", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kO2PdAmt));
    H.addParam((int)P::kO2PdAsym,
        Patch::Metadata::Param{
            .displayName = "PD Asym 2", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = asymFmt },
        S(P::kO2PdAsym));

    // ── Section C: Sub (16–24) ──
    H.addParam((int)P::kSubVol,
        Patch::Metadata::Param{
            .displayName = "Vol Sub", .defaultValue = 0.5f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kSubVol));
    H.addParam((int)P::kSubShape,
        Patch::Metadata::Param{
            .displayName = "Shape Sub", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kSubShape));
    H.addParam((int)P::kSubOct,
        Patch::Metadata::Param{
            .displayName = "Sub Oct", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .isEnum = true, .valueFormatter = octFmt },
        S(P::kSubOct));
    H.addParam((int)P::kSubAsym,
        Patch::Metadata::Param{
            .displayName = "Asym Sub", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = asymFmt },
        S(P::kSubAsym));
    H.addParam((int)P::kSubShpAmt,
        Patch::Metadata::Param{
            .displayName = "Shp Amt Sub", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kSubShpAmt));
    H.addParam((int)P::kSubPdSrc,
        Patch::Metadata::Param{
            .displayName = "PD Src Sub", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 26.f,
            .isEnum = true, .valueFormatter = modSrcFmt },
        S(P::kSubPdSrc));
    H.addParam((int)P::kSubPdAmt,
        Patch::Metadata::Param{
            .displayName = "PD Amt Sub", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kSubPdAmt));
    H.addParam((int)P::kSubPdAsym,
        Patch::Metadata::Param{
            .displayName = "PD Asym Sub", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = asymFmt },
        S(P::kSubPdAsym));
    H.addParam((int)P::kSubLPFq,
        Patch::Metadata::Param{
            .displayName = "LP Fq Sub", .defaultValue = 2000.f,
            .minValue = 40.f, .maxValue = 2000.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = freq },
        S(P::kSubLPFq));
    H.addParam((int)P::kNoiseVol,
        Patch::Metadata::Param{
            .displayName = "Noise Vol", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 2.f,
            .valueFormatter = pct },
        S(P::kNoiseVol));
    H.addParam((int)P::kNoiseFreq,
        Patch::Metadata::Param{
            .displayName = "Noise Fq", .defaultValue = 2000.f,
            .minValue = 40.f, .maxValue = 3000.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = freq },
        S(P::kNoiseFreq));
    H.addParam((int)P::kNoiseFilter,
        Patch::Metadata::Param{
            .displayName = "Noise Filt", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = noiseFiltFmt },
        S(P::kNoiseFilter));

    // ── Section D: Xmod (28–32) ──
    H.addParam((int)P::kMode,
        Patch::Metadata::Param{
            .displayName = "Mode", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 16.f,
            .isEnum = true, .valueFormatter = modeFmt },
        S(P::kMode));
    H.addParam((int)P::kColor,
        Patch::Metadata::Param{
            .displayName = "Color", .defaultValue = 0.5f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kColor));
    H.addParam((int)P::kInterval,
        Patch::Metadata::Param{
            .displayName = "Intvl", .defaultValue = 12.f,
            .minValue = -24.f, .maxValue = 24.f,
            .valueFormatter = semitones },
        S(P::kInterval));
    H.addParam((int)P::kSync,
        Patch::Metadata::Param{
            .displayName = "Sync", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kSync));
    H.addParam((int)P::kDetune,
        Patch::Metadata::Param{
            .displayName = "Detune", .defaultValue = 0.f,
            .minValue = -50.f, .maxValue = 50.f,
            .valueFormatter = detuneFmt },
        S(P::kDetune));

    // ── Section E: FM (33–40) ──
    H.addParam((int)P::kFmSrc,
        Patch::Metadata::Param{
            .displayName = "FM Source", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 26.f,
            .isEnum = true, .valueFormatter = modSrcFmt },
        S(P::kFmSrc));
    H.addParam((int)P::kFmIntvl,
        Patch::Metadata::Param{
            .displayName = "FM Interval", .defaultValue = 0.f,
            .minValue = -24.f, .maxValue = 24.f,
            .valueFormatter = semitones },
        S(P::kFmIntvl));
    H.addParam((int)P::kFmIdx,
        Patch::Metadata::Param{
            .displayName = "FM Amount", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kFmIdx));
    H.addParam((int)P::kFmFb,
        Patch::Metadata::Param{
            .displayName = "FM Feedback", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 0.8f,
            .valueFormatter = pct },
        S(P::kFmFb));
    H.addParam((int)P::kFmAtk,
        Patch::Metadata::Param{
            .displayName = "FM Attack", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 0.1f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = time },
        S(P::kFmAtk));
    H.addParam((int)P::kFmDec,
        Patch::Metadata::Param{
            .displayName = "FM Decay", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 4.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = time },
        S(P::kFmDec));
    H.addParam((int)P::kFmSus,
        Patch::Metadata::Param{
            .displayName = "FM Sustain", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kFmSus));
    H.addParam((int)P::kFmRel,
        Patch::Metadata::Param{
            .displayName = "FM Release", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 4.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = time },
        S(P::kFmRel));

    // ── Section F: Drive (41–47) ──
    H.addParam((int)P::kDrive,
        Patch::Metadata::Param{
            .displayName = "Drive Amt", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kDrive));
    H.addParam((int)P::kDrvType,
        Patch::Metadata::Param{
            .displayName = "Drive Type", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 15.f,
            .isEnum = true, .valueFormatter = drvFmt },
        S(P::kDrvType));
    H.addParam((int)P::kDrvMixA,
        Patch::Metadata::Param{
            .displayName = "Mix A", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 15.f,
            .isEnum = true, .valueFormatter = drvFmt },
        S(P::kDrvMixA));
    H.addParam((int)P::kDrvMixB,
        Patch::Metadata::Param{
            .displayName = "Mix B", .defaultValue = 3.f,
            .minValue = 0.f, .maxValue = 15.f,
            .isEnum = true, .valueFormatter = drvFmt },
        S(P::kDrvMixB));
    H.addParam((int)P::kDrvMix,
        Patch::Metadata::Param{
            .displayName = "Mix", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kDrvMix));
    H.addParam((int)P::kCutPre,
        Patch::Metadata::Param{
            .displayName = "F3→Drv", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kCutPre));
    H.addParam((int)P::kVelDrv,
        Patch::Metadata::Param{
            .displayName = "Vel→Drv", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kVelDrv));

    // ── Section G: Post (48–49) ──
    H.addParam((int)P::kPostDrv,
        Patch::Metadata::Param{
            .displayName = "Post Drive", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kPostDrv));
    H.addParam((int)P::kPostType,
        Patch::Metadata::Param{
            .displayName = "Post Type", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 15.f,
            .isEnum = true, .valueFormatter = drvFmt },
        S(P::kPostType));

    // ── Section H: F1 (50–57) ──
    H.addParam((int)P::kF1On,
        Patch::Metadata::Param{
            .displayName = "F1 On", .defaultValue = 1.f,
            .minValue = 20.f, .maxValue = 1.f,
            .isEnum = true, .valueFormatter = onFmt },
        S(P::kF1On));
    H.addParam((int)P::kF1Freq,
        Patch::Metadata::Param{
            .displayName = "F1 Freq", .defaultValue = 3000.f,
            .minValue = 0.f, .maxValue = 3000.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = freq },
        S(P::kF1Freq));
    H.addParam((int)P::kF1Width,
        Patch::Metadata::Param{
            .displayName = "F1 Width", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kF1Width));
    H.addParam((int)P::kF1Mode,
        Patch::Metadata::Param{
            .displayName = "F1 Mode", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 4.f,
            .isEnum = true, .valueFormatter = f1ModeFmt },
        S(P::kF1Mode));
    H.addParam((int)P::kF1Slope,
        Patch::Metadata::Param{
            .displayName = "F1 Slope", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 7.f,
            .isEnum = true, .valueFormatter = f1SlopeFmt },
        S(P::kF1Slope));
    H.addParam((int)P::kF1Band,
        Patch::Metadata::Param{
            .displayName = "F1 Band", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = f1BandFmt },
        S(P::kF1Band));
    H.addParam((int)P::kF1Ring,
        Patch::Metadata::Param{
            .displayName = "F1 Ring", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kF1Ring));
    H.addParam((int)P::kF1Drv,
        Patch::Metadata::Param{
            .displayName = "F1 Drv", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kF1Drv));

    // ── Section I: F2 (58–66) ──
    H.addParam((int)P::kF2On,
        Patch::Metadata::Param{
            .displayName = "F2 On", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .isEnum = true, .valueFormatter = onFmt },
        S(P::kF2On));
    H.addParam((int)P::kF2SerPar,
        Patch::Metadata::Param{
            .displayName = "F2 Ser/Par", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = serParFmt },
        S(P::kF2SerPar));
    H.addParam((int)P::kF2Freq,
        Patch::Metadata::Param{
            .displayName = "F2 Freq", .defaultValue = 3000.f,
            .minValue = 20.f, .maxValue = 3000.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = freq },
        S(P::kF2Freq));
    H.addParam((int)P::kF2Width,
        Patch::Metadata::Param{
            .displayName = "F2 Width", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kF2Width));
    H.addParam((int)P::kF2Mode,
        Patch::Metadata::Param{
            .displayName = "F2 Mode", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 4.f,
            .isEnum = true, .valueFormatter = f2ModeFmt },
        S(P::kF2Mode));
    H.addParam((int)P::kF2Slope,
        Patch::Metadata::Param{
            .displayName = "F2 Slope", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 7.f,
            .isEnum = true, .valueFormatter = f2SlopeFmt },
        S(P::kF2Slope));
    H.addParam((int)P::kF2Band,
        Patch::Metadata::Param{
            .displayName = "F2 Band", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = f2BandFmt },
        S(P::kF2Band));
    H.addParam((int)P::kF2Ring,
        Patch::Metadata::Param{
            .displayName = "F2 Ring", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kF2Ring));
    H.addParam((int)P::kF2Drv,
        Patch::Metadata::Param{
            .displayName = "F2 Drv", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kF2Drv));

    // ── Section J: Amp (69–75) ──
    H.addParam((int)P::kAtk,
        Patch::Metadata::Param{
            .displayName = "Amp Attack", .defaultValue = 0.001f,
            .minValue = 0.f, .maxValue = 1.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = time },
        S(P::kAtk));
    H.addParam((int)P::kDec,
        Patch::Metadata::Param{
            .displayName = "Amp Decay", .defaultValue = 0.3f,
            .minValue = 0.f, .maxValue = 4.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = time },
        S(P::kDec));
    H.addParam((int)P::kSus,
        Patch::Metadata::Param{
            .displayName = "Amp Sustain", .defaultValue = 0.7f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kSus));
    H.addParam((int)P::kRel,
        Patch::Metadata::Param{
            .displayName = "Amp Release", .defaultValue = 0.1f,
            .minValue = 0.01f, .maxValue = 2.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = time },
        S(P::kRel));
    H.addParam((int)P::kVol,
        Patch::Metadata::Param{
            .displayName = "Volume", .defaultValue = 1.f,
            .minValue = 0.f, .maxValue = 2.f,
            .macroOperation = Patch::Metadata::Param::MacroOperation::kMult,
            .valueFormatter = pct },
        S(P::kVol));
    H.addParam((int)P::kNorm,
        Patch::Metadata::Param{
            .displayName = "Normalize", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 5.f,
            .isEnum = true, .valueFormatter = normFmt },
        S(P::kNorm));
    H.addParam((int)P::kGlide,
        Patch::Metadata::Param{
            .displayName = "Glide", .defaultValue = 0.03f,
            .minValue = 0.f, .maxValue = 0.5f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = time },
        S(P::kGlide));

    // ── Section K: Mixer (76–79) ──
    H.addParam((int)P::kMixDry,
        Patch::Metadata::Param{
            .displayName = "Dry", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kMixDry));
    H.addParam((int)P::kMixSub,
        Patch::Metadata::Param{
            .displayName = "Sub", .defaultValue = 1.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kMixSub));
    H.addParam((int)P::kMixF1,
        Patch::Metadata::Param{
            .displayName = "F1", .defaultValue = 1.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kMixF1));
    H.addParam((int)P::kMixF2,
        Patch::Metadata::Param{
            .displayName = "F2", .defaultValue = 1.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kMixF2));

    // ── Section L: Mod (80–97) ──
    H.addParam((int)P::kClkDiv,
        Patch::Metadata::Param{
            .displayName = "Clock Div", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 12.f,
            .valueFormatter = clkDivFmt },
        S(P::kClkDiv));
    H.addParam((int)P::kModPdAmt,
        Patch::Metadata::Param{
            .displayName = "Mod PD", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kModPdAmt));
    H.addParam((int)P::kModPdAsym,
        Patch::Metadata::Param{
            .displayName = "Mod PD Asym", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = asymFmt },
        S(P::kModPdAsym));
    H.addParam((int)P::kLfoRate,
        Patch::Metadata::Param{
            .displayName = "LFO Rate", .defaultValue = 1.f,
            .minValue = 0.01f, .maxValue = 20.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = freq },
        S(P::kLfoRate));
    H.addParam((int)P::kLfoWave,
        Patch::Metadata::Param{
            .displayName = "LFO Wave", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 3.f,
            .isEnum = true, .valueFormatter = lfoWaveFmt },
        S(P::kLfoWave));
    H.addParam((int)P::kLfoReset,
        Patch::Metadata::Param{
            .displayName = "LFO Reset", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kLfoReset));
    H.addParam((int)P::kLfoAsym,
        Patch::Metadata::Param{
            .displayName = "LFO Asym", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = asymFmt },
        S(P::kLfoAsym));
    H.addParam((int)P::kLfoPdAmt,
        Patch::Metadata::Param{
            .displayName = "LFO PD", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kLfoPdAmt));
    H.addParam((int)P::kLfoPdAsym,
        Patch::Metadata::Param{
            .displayName = "LFO PD A", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = asymFmt },
        S(P::kLfoPdAsym));
    H.addParam((int)P::kLfoShpAmt,
        Patch::Metadata::Param{
            .displayName = "LFO Shape", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kLfoShpAmt));
    H.addParam((int)P::kAtk1,
        Patch::Metadata::Param{
            .displayName = "Atk 1", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = time },
        S(P::kAtk1));
    H.addParam((int)P::kDec1,
        Patch::Metadata::Param{
            .displayName = "Dec 1", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 4.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = time },
        S(P::kDec1));
    H.addParam((int)P::kSus1,
        Patch::Metadata::Param{
            .displayName = "Sus 1", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kSus1));
    H.addParam((int)P::kRel1,
        Patch::Metadata::Param{
            .displayName = "Rel 1", .defaultValue = 0.f,
            .minValue = 0.01f, .maxValue = 2.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = time },
        S(P::kRel1));
    H.addParam((int)P::kAtk2,
        Patch::Metadata::Param{
            .displayName = "Atk 2", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = time },
        S(P::kAtk2));
    H.addParam((int)P::kDec2,
        Patch::Metadata::Param{
            .displayName = "Dec 2", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 4.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = time },
        S(P::kDec2));
    H.addParam((int)P::kSus2,
        Patch::Metadata::Param{
            .displayName = "Sus 2", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kSus2));
    H.addParam((int)P::kRel2,
        Patch::Metadata::Param{
            .displayName = "Rel 2", .defaultValue = 0.f,
            .minValue = 0.01f, .maxValue = 2.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = time },
        S(P::kRel2));

    // ── Section M: Matrix (98–121) ──
    H.addParam((int)P::kM1Dst,
        Patch::Metadata::Param{
            .displayName = "M1 Dst", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 130.f,
            .isEnum = true, .valueFormatter = modDstFmt },
        S(P::kM1Dst));
    H.addParam((int)P::kM1Src,
        Patch::Metadata::Param{
            .displayName = "M1 Src", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 26.f,
            .isEnum = true, .valueFormatter = modSrcFmt },
        S(P::kM1Src));
    H.addParam((int)P::kM1Amt,
        Patch::Metadata::Param{
            .displayName = "M1 Amt", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kM1Amt));
    H.addParam((int)P::kM2Dst,
        Patch::Metadata::Param{
            .displayName = "M2 Dst", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 130.f,
            .isEnum = true, .valueFormatter = modDstFmt },
        S(P::kM2Dst));
    H.addParam((int)P::kM2Src,
        Patch::Metadata::Param{
            .displayName = "M2 Src", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 26.f,
            .isEnum = true, .valueFormatter = modSrcFmt },
        S(P::kM2Src));
    H.addParam((int)P::kM2Amt,
        Patch::Metadata::Param{
            .displayName = "M2 Amt", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kM2Amt));
    H.addParam((int)P::kM3Dst,
        Patch::Metadata::Param{
            .displayName = "M3 Dst", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 130.f,
            .isEnum = true, .valueFormatter = modDstFmt },
        S(P::kM3Dst));
    H.addParam((int)P::kM3Src,
        Patch::Metadata::Param{
            .displayName = "M3 Src", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 26.f,
            .isEnum = true, .valueFormatter = modSrcFmt },
        S(P::kM3Src));
    H.addParam((int)P::kM3Amt,
        Patch::Metadata::Param{
            .displayName = "M3 Amt", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kM3Amt));
    H.addParam((int)P::kM4Dst,
        Patch::Metadata::Param{
            .displayName = "M4 Dst", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 130.f,
            .isEnum = true, .valueFormatter = modDstFmt },
        S(P::kM4Dst));
    H.addParam((int)P::kM4Src,
        Patch::Metadata::Param{
            .displayName = "M4 Src", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 26.f,
            .isEnum = true, .valueFormatter = modSrcFmt },
        S(P::kM4Src));
    H.addParam((int)P::kM4Amt,
        Patch::Metadata::Param{
            .displayName = "M4 Amt", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kM4Amt));
    H.addParam((int)P::kM5Dst,
        Patch::Metadata::Param{
            .displayName = "M5 Dst", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 130.f,
            .isEnum = true, .valueFormatter = modDstFmt },
        S(P::kM5Dst));
    H.addParam((int)P::kM5Src,
        Patch::Metadata::Param{
            .displayName = "M5 Src", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 26.f,
            .isEnum = true, .valueFormatter = modSrcFmt },
        S(P::kM5Src));
    H.addParam((int)P::kM5Amt,
        Patch::Metadata::Param{
            .displayName = "M5 Amt", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kM5Amt));
    H.addParam((int)P::kM6Dst,
        Patch::Metadata::Param{
            .displayName = "M6 Dst", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 130.f,
            .isEnum = true, .valueFormatter = modDstFmt },
        S(P::kM6Dst));
    H.addParam((int)P::kM6Src,
        Patch::Metadata::Param{
            .displayName = "M6 Src", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 26.f,
            .isEnum = true, .valueFormatter = modSrcFmt },
        S(P::kM6Src));
    H.addParam((int)P::kM6Amt,
        Patch::Metadata::Param{
            .displayName = "M6 Amt", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kM6Amt));
    H.addParam((int)P::kM7Dst,
        Patch::Metadata::Param{
            .displayName = "M7 Dst", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 130.f,
            .isEnum = true, .valueFormatter = modDstFmt },
        S(P::kM7Dst));
    H.addParam((int)P::kM7Src,
        Patch::Metadata::Param{
            .displayName = "M7 Src", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 26.f,
            .isEnum = true, .valueFormatter = modSrcFmt },
        S(P::kM7Src));
    H.addParam((int)P::kM7Amt,
        Patch::Metadata::Param{
            .displayName = "M7 Amt", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kM7Amt));
    H.addParam((int)P::kM8Dst,
        Patch::Metadata::Param{
            .displayName = "M8 Dst", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 130.f,
            .isEnum = true, .valueFormatter = modDstFmt },
        S(P::kM8Dst));
    H.addParam((int)P::kM8Src,
        Patch::Metadata::Param{
            .displayName = "M8 Src", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 26.f,
            .isEnum = true, .valueFormatter = modSrcFmt },
        S(P::kM8Src));
    H.addParam((int)P::kM8Amt,
        Patch::Metadata::Param{
            .displayName = "M8 Amt", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kM8Amt));

    // ── Section N: F3 (67–68 + 129–130) ──
    H.addParam((int)P::kF3Freq,
        Patch::Metadata::Param{
            .displayName = "F3 Fq", .defaultValue = 12000.f,
            .minValue = 20.f, .maxValue = 12000.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = freq },
        S(P::kF3Freq));
    H.addParam((int)P::kF3Res,
        Patch::Metadata::Param{
            .displayName = "F3 Res", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = f3ResFmt },
        S(P::kF3Res));
    H.addParam((int)P::kF3Freq2,
        Patch::Metadata::Param{
            .displayName = "F3 Fq2", .defaultValue = 12000.f,
            .minValue = 20.f, .maxValue = 12000.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = freq },
        S(P::kF3Freq2));
    H.addParam((int)P::kF3Res2,
        Patch::Metadata::Param{
            .displayName = "F3 Res2", .defaultValue = 0.f,
            .minValue = -1.f, .maxValue = 1.f,
            .valueFormatter = f3ResFmt },
        S(P::kF3Res2));

    // ── Section O: F1/F2 Type (122–123) ──
    H.addParam((int)P::kF1Type,
        Patch::Metadata::Param{
            .displayName = "F1 Type", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 3.f,
            .isEnum = true, .valueFormatter = typeFmt },
        S(P::kF1Type));
    H.addParam((int)P::kF2Type,
        Patch::Metadata::Param{
            .displayName = "F2 Type", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 3.f,
            .isEnum = true, .valueFormatter = typeFmt },
        S(P::kF2Type));

    // ── Section P: F4 (124–128) ──
    H.addParam((int)P::kF4On,
        Patch::Metadata::Param{
            .displayName = "F4 On", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .isEnum = true, .valueFormatter = onFmt },
        S(P::kF4On));
    H.addParam((int)P::kF4Freq,
        Patch::Metadata::Param{
            .displayName = "F4 Fq", .defaultValue = 12000.f,
            .minValue = 20.f, .maxValue = 12000.f,
            .editCurve = Patch::Metadata::Param::Curve::kExponential,
            .valueFormatter = freq },
        S(P::kF4Freq));
    H.addParam((int)P::kF4Mode,
        Patch::Metadata::Param{
            .displayName = "F4 Mode", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 3.f,
            .isEnum = true, .valueFormatter = f4ModeFmt },
        S(P::kF4Mode));
    H.addParam((int)P::kF4Slope,
        Patch::Metadata::Param{
            .displayName = "F4 Slope", .defaultValue = 0.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kF4Slope));
    H.addParam((int)P::kF4Mix,
        Patch::Metadata::Param{
            .displayName = "F4 Mix", .defaultValue = 1.f,
            .minValue = 0.f, .maxValue = 1.f,
            .valueFormatter = pct },
        S(P::kF4Mix));

    // ── Layout (7 sections) ──
    using EE = Patch::Metadata::EditorLayout::EditorElement;
    using ET = EE::Type;

    auto& L = metadata.layoutFlat;
    L.sections.resize(7);

    L.sections[0].name = "Oscillator";
    L.sections[0].shortName = "Osc";
    L.sections[0].elements = std::vector<EE>{
        { .type = ET::kParam, .id = (int)P::kO1Shape },
        { .type = ET::kParam, .id = (int)P::kO1Asym },
        { .type = ET::kParam, .id = (int)P::kO1Vol },
        { .type = ET::kParam, .id = (int)P::kO1ShpT },
        { .type = ET::kParam, .id = (int)P::kO1ShpAmt },
        { .type = ET::kParam, .id = (int)P::kO1PdSrc },
        { .type = ET::kParam, .id = (int)P::kO1PdAmt },
        { .type = ET::kParam, .id = (int)P::kO1PdAsym },
        { .type = ET::kParam, .id = (int)P::kO2Shape },
        { .type = ET::kParam, .id = (int)P::kO2Asym },
        { .type = ET::kParam, .id = (int)P::kO2Vol },
        { .type = ET::kParam, .id = (int)P::kO2ShpT },
        { .type = ET::kParam, .id = (int)P::kO2ShpAmt },
        { .type = ET::kParam, .id = (int)P::kO2PdSrc },
        { .type = ET::kParam, .id = (int)P::kO2PdAmt },
        { .type = ET::kParam, .id = (int)P::kO2PdAsym },
        { .type = ET::kParam, .id = (int)P::kSubVol },
        { .type = ET::kParam, .id = (int)P::kSubShape },
        { .type = ET::kParam, .id = (int)P::kSubOct },
        { .type = ET::kParam, .id = (int)P::kSubAsym },
        { .type = ET::kParam, .id = (int)P::kSubShpAmt },
        { .type = ET::kParam, .id = (int)P::kSubPdSrc },
        { .type = ET::kParam, .id = (int)P::kSubPdAmt },
        { .type = ET::kParam, .id = (int)P::kSubPdAsym },
        { .type = ET::kParam, .id = (int)P::kSubLPFq },
        { .type = ET::kParam, .id = (int)P::kNoiseVol },
        { .type = ET::kParam, .id = (int)P::kNoiseFreq },
        { .type = ET::kParam, .id = (int)P::kNoiseFilter },
    };

    L.sections[1].name = "Shaper";
    L.sections[1].shortName = "Xmod";
    L.sections[1].elements = std::vector<EE>{
        { .type = ET::kParam, .id = (int)P::kMode },
        { .type = ET::kParam, .id = (int)P::kColor },
        { .type = ET::kParam, .id = (int)P::kInterval },
        { .type = ET::kParam, .id = (int)P::kSync },
        { .type = ET::kParam, .id = (int)P::kDetune },
        { .type = ET::kParam, .id = (int)P::kDrive },
        { .type = ET::kParam, .id = (int)P::kDrvType },
        { .type = ET::kParam, .id = (int)P::kDrvMixA },
        { .type = ET::kParam, .id = (int)P::kDrvMixB },
        { .type = ET::kParam, .id = (int)P::kDrvMix },
        { .type = ET::kParam, .id = (int)P::kCutPre },
        { .type = ET::kParam, .id = (int)P::kVelDrv },
        { .type = ET::kParam, .id = (int)P::kPostDrv },
        { .type = ET::kParam, .id = (int)P::kPostType },
        { .type = ET::kParam, .id = (int)P::kFmSrc },
        { .type = ET::kParam, .id = (int)P::kFmIntvl },
        { .type = ET::kParam, .id = (int)P::kFmIdx },
        { .type = ET::kParam, .id = (int)P::kFmFb },
        { .type = ET::kParam, .id = (int)P::kFmAtk },
        { .type = ET::kParam, .id = (int)P::kFmDec },
        { .type = ET::kParam, .id = (int)P::kFmSus },
        { .type = ET::kParam, .id = (int)P::kFmRel },
    };

    L.sections[2].name = "Filter";
    L.sections[2].shortName = "Filter";
    L.sections[2].elements = std::vector<EE>{
        // F1
        { .type = ET::kParam, .id = (int)P::kF1Type },
        { .type = ET::kParam, .id = (int)P::kF1On },
        { .type = ET::kParam, .id = (int)P::kF1Freq },
        { .type = ET::kParam, .id = (int)P::kF1Width },
        { .type = ET::kParam, .id = (int)P::kF1Mode },
        { .type = ET::kParam, .id = (int)P::kF1Slope },
        { .type = ET::kParam, .id = (int)P::kF1Band },
        { .type = ET::kParam, .id = (int)P::kF1Ring },
        { .type = ET::kParam, .id = (int)P::kF1Drv },
        // F2
        { .type = ET::kParam, .id = (int)P::kF2Type },
        { .type = ET::kParam, .id = (int)P::kF2On },
        { .type = ET::kParam, .id = (int)P::kF2SerPar },
        { .type = ET::kParam, .id = (int)P::kF2Freq },
        { .type = ET::kParam, .id = (int)P::kF2Width },
        { .type = ET::kParam, .id = (int)P::kF2Mode },
        { .type = ET::kParam, .id = (int)P::kF2Slope },
        { .type = ET::kParam, .id = (int)P::kF2Band },
        { .type = ET::kParam, .id = (int)P::kF2Ring },
        { .type = ET::kParam, .id = (int)P::kF2Drv },
        // F3
        { .type = ET::kParam, .id = (int)P::kF3Freq },
        { .type = ET::kParam, .id = (int)P::kF3Res },
        { .type = ET::kParam, .id = (int)P::kF3Freq2 },
        { .type = ET::kParam, .id = (int)P::kF3Res2 },
        // F4
        { .type = ET::kParam, .id = (int)P::kF4On },
        { .type = ET::kParam, .id = (int)P::kF4Freq },
        { .type = ET::kParam, .id = (int)P::kF4Mode },
        { .type = ET::kParam, .id = (int)P::kF4Slope },
        { .type = ET::kParam, .id = (int)P::kF4Mix },
    };

    L.sections[3].name = "Mixer";
    L.sections[3].shortName = "Mix";
    L.sections[3].elements = std::vector<EE>{
        { .type = ET::kParam, .id = (int)P::kVol },
        { .type = ET::kParam, .id = (int)P::kMixDry },
        { .type = ET::kParam, .id = (int)P::kMixSub },
        { .type = ET::kParam, .id = (int)P::kMixF1 },
        { .type = ET::kParam, .id = (int)P::kMixF2 },
        { .type = ET::kParam, .id = (int)P::kNorm },
        { .type = ET::kParam, .id = (int)P::kGlide },
    };

    L.sections[4].name = "Envelope";
    L.sections[4].shortName = "Env";
    L.sections[4].elements = std::vector<EE>{
        { .type = ET::kParam, .id = (int)P::kAtk },
        { .type = ET::kParam, .id = (int)P::kDec },
        { .type = ET::kParam, .id = (int)P::kSus },
        { .type = ET::kParam, .id = (int)P::kRel },
        { .type = ET::kParam, .id = (int)P::kAtk1 },
        { .type = ET::kParam, .id = (int)P::kDec1 },
        { .type = ET::kParam, .id = (int)P::kSus1 },
        { .type = ET::kParam, .id = (int)P::kRel1 },
        { .type = ET::kParam, .id = (int)P::kAtk2 },
        { .type = ET::kParam, .id = (int)P::kDec2 },
        { .type = ET::kParam, .id = (int)P::kSus2 },
        { .type = ET::kParam, .id = (int)P::kRel2 },
    };

    L.sections[5].name = "LFO";
    L.sections[5].shortName = "LFO";
    L.sections[5].elements = std::vector<EE>{
        { .type = ET::kParam, .id = (int)P::kLfoRate },
        { .type = ET::kParam, .id = (int)P::kLfoWave },
        { .type = ET::kParam, .id = (int)P::kLfoReset },
        { .type = ET::kParam, .id = (int)P::kLfoAsym },
        { .type = ET::kParam, .id = (int)P::kLfoPdAmt },
        { .type = ET::kParam, .id = (int)P::kLfoPdAsym },
        { .type = ET::kParam, .id = (int)P::kLfoShpAmt },
    };

    L.sections[6].name = "Matrix";
    L.sections[6].shortName = "Matrix";
    L.sections[6].elements = std::vector<EE>{
        { .type = ET::kParam, .id = (int)P::kClkDiv },
        { .type = ET::kParam, .id = (int)P::kModPdAmt },
        { .type = ET::kParam, .id = (int)P::kModPdAsym },
        { .type = ET::kParam, .id = (int)P::kM1Dst },
        { .type = ET::kParam, .id = (int)P::kM1Src },
        { .type = ET::kParam, .id = (int)P::kM1Amt },
        { .type = ET::kParam, .id = (int)P::kM2Dst },
        { .type = ET::kParam, .id = (int)P::kM2Src },
        { .type = ET::kParam, .id = (int)P::kM2Amt },
        { .type = ET::kParam, .id = (int)P::kM3Dst },
        { .type = ET::kParam, .id = (int)P::kM3Src },
        { .type = ET::kParam, .id = (int)P::kM3Amt },
        { .type = ET::kParam, .id = (int)P::kM4Dst },
        { .type = ET::kParam, .id = (int)P::kM4Src },
        { .type = ET::kParam, .id = (int)P::kM4Amt },
        { .type = ET::kParam, .id = (int)P::kM5Dst },
        { .type = ET::kParam, .id = (int)P::kM5Src },
        { .type = ET::kParam, .id = (int)P::kM5Amt },
        { .type = ET::kParam, .id = (int)P::kM6Dst },
        { .type = ET::kParam, .id = (int)P::kM6Src },
        { .type = ET::kParam, .id = (int)P::kM6Amt },
        { .type = ET::kParam, .id = (int)P::kM7Dst },
        { .type = ET::kParam, .id = (int)P::kM7Src },
        { .type = ET::kParam, .id = (int)P::kM7Amt },
        { .type = ET::kParam, .id = (int)P::kM8Dst },
        { .type = ET::kParam, .id = (int)P::kM8Src },
        { .type = ET::kParam, .id = (int)P::kM8Amt },
    };

    metadata.layout23 = metadata.layoutFlat;
}

} // namespace polysynth

PSYN_REGISTER_CPP_VOICE(polysynth::XzVoice)   
