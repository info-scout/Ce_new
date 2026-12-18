// SPDX-License-Identifier: MIT
// XBUZZ v5.2 — 131 params, mono, Cortex-M4 @ 180 MHz
#pragma once
#ifndef XBUZZ_DSP_H
#define XBUZZ_DSP_H

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace xbuzz {

// ─── Constants ───────────────────────────────────────────────────────────────

static constexpr int NUM_PARAMS = 131;
static constexpr float TWO_PI = 6.2831853f;
static constexpr float LOG2_RANGE = 6.2288f;

// ─── Param Enum ──────────────────────────────────────────────────────────────

enum XzParam : int {
    // OSC1 (0–7)
    kO1Shape = 0, kO1Asym, kO1Vol, kO1ShpT, kO1ShpAmt, kO1PdSrc, kO1PdAmt, kO1PdAsym,
    // OSC2 (8–15)
    kO2Shape = 8, kO2Asym, kO2Vol, kO2ShpT, kO2ShpAmt, kO2PdSrc, kO2PdAmt, kO2PdAsym,
    // SUB (16–24)
    kSubVol = 16, kSubShape, kSubOct, kSubAsym, kSubShpAmt, kSubPdSrc, kSubPdAmt, kSubPdAsym, kSubLPFq,
    // NOISE (25–27)
    kNoiseVol = 25, kNoiseFreq, kNoiseFilter,
    // XMOD (28–32)
    kMode = 28, kColor, kInterval, kSync, kDetune,
    // FM (33–40)
    kFmSrc = 33, kFmIntvl, kFmIdx, kFmFb, kFmAtk, kFmDec, kFmSus, kFmRel,
    // DRV (41–47)
    kDrive = 41, kDrvType, kDrvMixA, kDrvMixB, kDrvMix, kCutPre, kVelDrv,
    // POST (48–49)
    kPostDrv = 48, kPostType,
    // F1 (50–57)
    kF1On = 50, kF1Freq, kF1Width, kF1Mode, kF1Slope, kF1Band, kF1Ring, kF1Drv,
    // F2 (58–66)
    kF2On = 58, kF2SerPar, kF2Freq, kF2Width, kF2Mode, kF2Slope, kF2Band, kF2Ring, kF2Drv,
    // F3 (67–68)
    kF3Freq = 67, kF3Res,
    // AMP (69–75)
    kAtk = 69, kDec, kSus, kRel, kVol, kNorm, kGlide,
    // MIXER (76–79)
    kMixDry = 76, kMixSub, kMixF1, kMixF2,
    // MOD (80–97)
    kClkDiv = 80, kModPdAmt, kModPdAsym,
    kLfoRate, kLfoWave,
    kLfoReset, kLfoAsym, kLfoPdAmt, kLfoPdAsym, kLfoShpAmt,
    kAtk1, kDec1, kSus1, kRel1,
    kAtk2, kDec2, kSus2, kRel2,
    // MATRIX (98–121)
    kM1Dst = 98, kM1Src, kM1Amt,
    kM2Dst, kM2Src, kM2Amt,
    kM3Dst, kM3Src, kM3Amt,
    kM4Dst, kM4Src, kM4Amt,
    kM5Dst, kM5Src, kM5Amt,
    kM6Dst, kM6Src, kM6Amt,
    kM7Dst, kM7Src, kM7Amt,
    kM8Dst, kM8Src, kM8Amt,
    // F1/F2 TYPE (122–123)
    kF1Type = 122, kF2Type,
    // F4 (124–128)
    kF4On, kF4Freq, kF4Mode, kF4Slope, kF4Mix,
    // F3 EQ2 (129–130)
    kF3Freq2, kF3Res2,
};

// ─── Bounds ──────────────────────────────────────────────────────────────────

static constexpr float kLo[NUM_PARAMS] = {
    // OSC1
    0, -1, 0, 0, 0, 0, 0, -1,
    // OSC2
    0, -1, 0, 0, 0, 0, 0, -1,
    // SUB
    0, 0, 0, -1, 0, 0, 0, -1, 40,
    // NOISE
    0, 40, -1,
    // XMOD
    0, 0, -24, 0, -50,
    // FM
    0, -24, -1, 0, 0, 0, 0, 0,
    // DRV
    0, 0, 0, 0, 0, 0, 0,
    // POST
    0, 0,
    // F1
    0, 0, 0, 0, 0, 0, 0, 0,
    // F2
    0, 0, 0, 0, 0, 0, 0, 0, 0,
    // F3
    20, -1,
    // AMP
    0, 0, 0, 0.f, 0, 0, 0,
    // MIXER
    0, 0, 0, 0,
    // MOD
    0, 0, -1,
    0.01f, 0,
    0, -1, 0, -1, 0,
    0, 0, 0, 0.01f,
    0, 0, 0, 0.01f,
    // MATRIX
    0, 0, -1,  0, 0, -1,  0, 0, -1,  0, 0, -1,
    0, 0, -1,  0, 0, -1,  0, 0, -1,  0, 0, -1,
    // F1/F2 TYPE
    0, 0,
    // F4
    0, 20, 0, 0, 0,
    // F3 EQ2
    20, -1,
};

static constexpr float kHi[NUM_PARAMS] = {
    // OSC1
    1, 1, 1, 10, 1, 26, 1, 1,
    // OSC2
    1, 1, 1, 10, 1, 26, 1, 1,
    // SUB
    1, 1, 1, 1, 1, 26, 1, 1, 2000,
    // NOISE
    2, 3000, 1,
    // XMOD
    16, 1, 24, 1, 50,
    // FM
    26, 24, 1, 0.8f, 0.1f, 4, 1, 4,
    // DRV
    1, 15, 15, 15, 1, 1, 1,
    // POST
    1, 15,
    // F1
    1, 3000, 1, 4, 7, 1, 1, 1,
    // F2
    1, 1, 3000, 1, 4, 7, 1, 1, 1,
    // F3
    12000, 1,
    // AMP
    1, 4, 1, 2, 2, 5, 0.5f,
    // MIXER
    1, 1, 1, 1,
    // MOD
    12, 1, 1,
    20.f, 3,
    1, 1, 1, 1, 1,
    1, 4, 1, 2,
    1, 4, 1, 2,
    // MATRIX
    NUM_PARAMS-1, 26, 1,  NUM_PARAMS-1, 26, 1,  NUM_PARAMS-1, 26, 1,  NUM_PARAMS-1, 26, 1,
    NUM_PARAMS-1, 26, 1,  NUM_PARAMS-1, 26, 1,  NUM_PARAMS-1, 26, 1,  NUM_PARAMS-1, 26, 1,
    // F1/F2 TYPE
    3, 3,
    // F4
    1, 12000, 3, 1, 1,
    // F3 EQ2
    12000, 1,
};

// ─── Name Table ──────────────────────────────────────────────────────────────

static constexpr std::array<const char*, NUM_PARAMS> kNames = {
    "O1 Shape","O1 Asym","Vol 1","Shp T","Shp Amt","PD Src","PD Amt","PD Asym",
    "O2 Shape","O2 Asym","Vol 2","Shp T","Shp Amt","PD Src","PD Amt","PD Asym",
    "Sub Vol","Sub Shp","Sub Oct","Sub Asym","Sub Shp","Sub PD","Sub PD A","Sub PD S","Sub LP",
    "Noise Vol","Noise Fq","Noise Filt",
    "Mode","Color","Intvl","Sync","Detune",
    "FM Src","FM Intvl","FM Idx","FM Fb","FM Atk","FM Dec","FM Sus","FM Rel",
    "Drive","Type","Mix A","Mix B","Mix","F3>Drv","Vel>Drv",
    "Post","Post T",
    "F1 On","F1 Fq","F1 Wdth","F1 Mode","F1 Slope","F1 Band","F1 Ring","F1 Drv",
    "F2 On","F2 Ser","F2 Fq","F2 Wdth","F2 Mode","F2 Slope","F2 Band","F2 Ring","F2 Drv",
    "F3 Fq","F3 Res",
    "Atk","Dec","Sus","Rel","Vol","Norm","Glide",
    "Dry","Sub Vol","F1 Vol","F2 Vol",
    "Clk Div","Mod PD","Mod PD A",
    "LFO Rt","LFO Wv",
    "LFO Rst","LFO Asym","LFO PD","LFO PD A","LFO Shp",
    "Atk 1","Dec 1","Sus 1","Rel 1",
    "Atk 2","Dec 2","Sus 2","Rel 2",
    "M1 Dst","M1 Src","M1 Amt",
    "M2 Dst","M2 Src","M2 Amt",
    "M3 Dst","M3 Src","M3 Amt",
    "M4 Dst","M4 Src","M4 Amt",
    "M5 Dst","M5 Src","M5 Amt",
    "M6 Dst","M6 Src","M6 Amt",
    "M7 Dst","M7 Src","M7 Amt",
    "M8 Dst","M8 Src","M8 Amt",
    "F1 Type","F2 Type",
    "F4 On","F4 Fq","F4 Mode","F4 Slope","F4 Mix",
    "F3 Fq2","F3 Res2",
};

// ─── Mod Source Names ────────────────────────────────────────────────────────

static constexpr std::array<const char*, 27> kSrcNames = {
    "None","Vel","Time","Note",
    "C Out","M Out","Xmod","C×M",
    "Sub","Drv Out",
    "F1 Fq","F2 Fq",
    "F1 LP","F1 BP","F1 HP",
    "F2 LP","F2 BP","F2 HP",
    "Amp Env","Osc LFO",
    "C LFO","M LFO","Sub LFO",
    "Env 1","Env 2",
    "LFO","LFO Clk",
};

// ─── Fast Math ───────────────────────────────────────────────────────────────

inline float fastPow2(float x) {
    int i = (int)std::floor(x);
    float f = x - (float)i;
    float twoF = 1.0f + f * (1.3862944f + f * (0.2402265f + f * 0.026765f));
    uint32_t bits = (uint32_t)(127 + i) << 23;
    float twoI;
    std::memcpy(&twoI, &bits, 4);
    return twoF * twoI;
}

inline float fastSine(float phase) {
    float q = phase * 4.0f;
    int quadrant = (int)q;
    float t = q - (float)quadrant;
    if (quadrant >= 2) t = 1.0f - t;
    float h = t * t;
    float s = t * (1.5707964f + h * (-0.6459641f + h * 0.0796926f));
    return (quadrant == 0 || quadrant == 1) ? s : -s;
}

inline float fastCos(float x) { return fastSine(x + 1.5707963f); }

inline float fastTanh(float x) {
    float x2 = x * x;
    float num = x * (28.0f + x2);
    float den = 28.0f + 3.0f * x2;
    return num / den;
}

inline float fastLog2(float x) {
    uint32_t bits;
    std::memcpy(&bits, &x, 4);
    int exp = (int)(bits >> 23) - 127;
    float mantissa = (float)((bits & 0x7FFFFF) | 0x800000) * (1.0f / 8388608.0f) - 1.0f;
    return (float)exp + mantissa * (1.442695f + mantissa * (-0.721348f + mantissa * 0.480899f));
}

inline float lfoWave(float phase, float wave) {
    float s = fastSine(phase);
    float t = 4.0f * std::abs(phase - 0.5f) - 1.0f;
    float a = 2.0f * phase - 1.0f;
    float q = (phase < 0.5f) ? 1.0f : -1.0f;
    float i = std::floor(wave);
    float f = wave - i;
    float w0, w1;
    switch (std::clamp((int)i, 0, 2)) {
        case 0:  w0 = s; w1 = t; break;
        case 1:  w0 = t; w1 = a; break;
        default: w0 = a; w1 = q; break;
    }
    return w0 * (1.0f - f) + w1 * f;
}

// ─── Utility ─────────────────────────────────────────────────────────────────

inline float SoftClip(float x) { return x / (1.0f + std::abs(x)); }

inline float DiodeClip(float x) {
    if (x > 0.0f) return x * (1.0f + 0.5f * x);
    return x * 0.1f;
}

inline float WaveFold(float x, float amount) {
    const float scale = 1.0f + (0.02f + amount) * 7.0f;
    x *= scale;
    x = std::abs(x);
    x = x - std::floor(x);
    x = 2.0f * x - 1.0f;
    return x;
}

// ─── VPS Phase Warp ─────────────────────────────────────────────────────────

inline float vpsWarp(float phi, float v, float d) {
    if (phi < d)
        return (phi / d) * v;
    else
        return v + ((phi - d) / (1.0f - d)) * (1.0f - v);
}

inline float oscPHD(float phase, float shape, float asym) {
    float v = 0.5f * (1.0f - shape);
    float d = 0.5f + asym * 0.25f;
    float warped = vpsWarp(phase, v, d);
    return fastSine(warped);
}

// ─── PD Stage ────────────────────────────────────────────────────────────────

inline float pdWarpPhase(float phase, float amt, float asym, float modSig) {
    if (amt < 0.001f) return phase;
    float d = 0.5f + (asym * 0.25f + modSig * amt * 0.25f);
    d = std::clamp(d, 0.01f, 0.99f);
    return vpsWarp(phase, 0.5f, d);
}

// ─── Shaper Types ────────────────────────────────────────────────────────────

inline float ShaperTanh(float x, float amt) {
    float g = 1.0f + amt * 19.0f;
    return fastTanh(x * g) / fastTanh(g);
}

inline float ShaperFold(float x, float amt) {
    float scale = 1.0f + amt * 6.0f;
    x *= scale;
    x = std::abs(x);
    x = x - std::floor(x);
    return 2.0f * x - 1.0f;
}

inline float ShaperClip(float x, float amt) {
    float thresh = 1.0f - amt * 0.8f;
    return std::clamp(x / thresh, -1.0f, 1.0f) * thresh;
}

inline float ShaperMorph(float x, float amt) {
    float t = ShaperTanh(x, amt);
    float f = ShaperFold(x, amt);
    float w = amt * amt;
    return t * (1.0f - w) + f * w;
}

inline float OscShaped(float x, int type, float amt) {
    switch (type) {
        case 0: return ShaperTanh(x, amt);
        case 1: return ShaperFold(x, amt);
        case 2: return ShaperClip(x, amt);
        case 3: return ShaperMorph(x, amt);
        case 4: {
            float g = 1.0f + amt * 4.0f;
            return x * g / (1.0f + std::abs(x * g));
        }
        case 5: {
            return fastSine(x * 3.14159f);
        }
        case 6: {
            float t = 1.0f - amt * 0.5f;
            return std::clamp(x * (1.0f + amt), -t, t) * (1.0f / t);
        }
        case 7: {
            return std::abs(x * (1.0f + amt)) - 0.5f * amt;
        }
        case 8: {
            return x + amt * 0.5f * x * std::abs(x);
        }
        case 9: {
            float g = 1.0f + amt * 11.0f;
            return fastTanh(x * g) / fastTanh(g);
        }
        case 10: {
            float pt = 1.0f / (1.0f + amt * 2.0f);
            float nt = 1.0f / (1.0f + amt * 5.0f);
            return (x > 0.0f) ? x / (1.0f + x / pt)
                              : x / (1.0f + (-x) / nt);
        }
        default: return x;
    }
}

// ─── Full Osc Dispatch ───────────────────────────────────────────────────────

inline float OscPHD(float phase, float shape, float asym,
                    int shpType, float shpAmt,
                    float pdAmt, float pdAsym, float pdSrcVal)
{
    float p = pdWarpPhase(phase, pdAmt, pdAsym, pdSrcVal);
    float raw = oscPHD(p, shape, asym);
    if (shpAmt > 0.001f)
        raw = OscShaped(raw, shpType, shpAmt);
    return raw;
}

// ─── 17 Xmod Algorithms ──────────────────────────────────────────────────────

inline float XmodCrossfade(float c, float m, float color) {
    const float a = fastCos(1.5707963f * color);
    const float b = fastSine(1.5707963f * color);
    return c * a + m * b;
}

inline float XmodFold(float c, float m, float color) {
    float x = c + m + 0.05f * c * m;
    return WaveFold(x, color);
}

inline float XmodAnalogRing(float c, float m, float color) {
    float x = c * m;
    x *= 1.0f + color * 3.0f;
    return DiodeClip(x);
}

inline float XmodDigitalRing(float c, float m, float color) {
    float x = c * m;
    x *= 1.0f + color * 5.0f;
    return SoftClip(x);
}

inline float XmodXor(float c, float m, float color) {
    int16_t a = (int16_t)std::clamp(c * 32767.0f, -32768.0f, 32767.0f);
    int16_t b = (int16_t)std::clamp(m * 32767.0f, -32768.0f, 32767.0f);
    int nbits = std::max(1, (int)std::lround(color * 16.0f));
    uint16_t mask = (nbits >= 16) ? 0xFFFFu : ((1u << nbits) - 1u);
    uint16_t ua = (uint16_t)a, ub = (uint16_t)b;
    uint16_t result = (ua & mask) ^ (ub & mask);
    uint16_t fin = (ua & ~mask) | result;
    return (float)((int16_t)fin) / 32767.0f;
}

inline float XmodComparator(float c, float m, float color) {
    if (color < 0.33f) {
        float t = color / 0.33f;
        float s1 = (c >= 0.0f) ? c : m;
        return (1.0f - t) * c + t * s1;
    } else if (color < 0.66f) {
        float t = (color - 0.33f) / 0.33f;
        float s1 = (c >= 0.0f) ? c : m;
        float s2 = (std::abs(c) > std::abs(m)) ? m : c;
        return (1.0f - t) * s1 + t * s2;
    } else {
        float t = (color - 0.66f) / 0.34f;
        float s2 = (std::abs(c) > std::abs(m)) ? m : c;
        float s3 = (c >= 0.0f) ? -m : m;
        return (1.0f - t) * s2 + t * s3;
    }
}

inline float XmodAdditive(float c, float m, float color) {
    float a = 1.0f - color;
    float b = color;
    return (c * a + m * b) * 2.0f;
}

inline float XmodSubtractive(float c, float m, float color) {
    float a = 1.0f - color;
    float b = color;
    return (c * a - m * b) * 2.0f;
}

inline float XmodAM(float c, float m, float color) {
    float modulated = c * (1.0f + m * color);
    return modulated / (1.0f + color);
}

inline float XmodHeterodyne(float c, float m, float color) {
    float sum = std::abs(c + m);
    float diff = std::abs(c - m);
    return (sum - diff) * (1.0f + color * 3.0f);
}

inline float XmodRingPure(float c, float m, float color) {
    return c * m * (1.0f + color * 3.0f);
}

inline float XmodWavefold(float c, float m, float color) {
    return WaveFold(c + m, color);
}

inline float XmodAbsDiff(float c, float m, float color) {
    float d = c - m;
    return (d < 0.0f ? -d : d) * (1.0f + color);
}

inline float XmodSnh(float c, float m, float color) {
    float gate = std::abs(m);
    return c * gate + m * (1.0f - gate) * color;
}

inline float XmodMinMax(float c, float m, float color) {
    float mn = std::min(c, m);
    float mx = std::max(c, m);
    return mn * (1.0f - color) + mx * color;
}

inline float XmodAnd(float c, float m, float) {
    int16_t a = (int16_t)std::clamp(c * 32767.0f, -32768.0f, 32767.0f);
    int16_t b = (int16_t)std::clamp(m * 32767.0f, -32768.0f, 32767.0f);
    return (float)((int16_t)((uint16_t)a & (uint16_t)b)) / 32767.0f;
}

inline float XmodOr(float c, float m, float) {
    int16_t a = (int16_t)std::clamp(c * 32767.0f, -32768.0f, 32767.0f);
    int16_t b = (int16_t)std::clamp(m * 32767.0f, -32768.0f, 32767.0f);
    return (float)((int16_t)((uint16_t)a | (uint16_t)b)) / 32767.0f;
}

inline float Xmod(int mode, float c, float m, float color) {
    switch (mode) {
        case 0:  return XmodCrossfade(c, m, color);
        case 1:  return XmodFold(c, m, color);
        case 2:  return XmodAnalogRing(c, m, color);
        case 3:  return XmodDigitalRing(c, m, color);
        case 4:  return XmodXor(c, m, color);
        case 5:  return XmodComparator(c, m, color);
        case 6:  return XmodAdditive(c, m, color);
        case 7:  return XmodSubtractive(c, m, color);
        case 8:  return XmodAM(c, m, color);
        case 9:  return XmodHeterodyne(c, m, color);
        case 10: return XmodRingPure(c, m, color);
        case 11: return XmodWavefold(c, m, color);
        case 12: return XmodAbsDiff(c, m, color);
        case 13: return XmodSnh(c, m, color);
        case 14: return XmodMinMax(c, m, color);
        case 15: return XmodAnd(c, m, color);
        case 16: return XmodOr(c, m, color);
        default: return c;
    }
}

// ─── Drive ───────────────────────────────────────────────────────────────────

struct DriveCache {
    float cachedDrive = -1.0f;
    int cachedType = -1;
    float preGain = 1.0f;
    float postGain = 1.0f;

    inline void update(float drive, int type) {
        if (drive == cachedDrive && type == cachedType) return;
        cachedDrive = drive;
        cachedType = type;
        float d2 = drive * drive;
        float ga = drive * 0.5f;
        float gb = d2 * d2 * drive * 24.0f;
        preGain = ga + (gb - ga) * d2;
        float squished = drive * (2.0f - drive);
        postGain = 1.0f / SoftClip(0.33f + squished * (preGain - 0.33f));
    }
};

inline float driveSoft(float x) { return x / (1.0f + std::abs(x)); }

inline float driveAsym(float x, float drive) {
    float posThresh = 1.0f / (1.0f + drive * 3.0f);
    float negThresh = 1.0f / (1.0f + drive * 1.0f);
    if (x > 0.0f) return x / (1.0f + x / posThresh);
    return x / (1.0f + (-x) / negThresh);
}

inline float driveFold(float x, float drive) { return WaveFold(x, drive); }

inline float driveTanh(float x, float drive) {
    float g = 1.0f + drive * 6.0f;
    return fastTanh(x * g) / fastTanh(g);
}

inline float driveSag(float x, float drive, float& sagState, float invSr) {
    float sagCoeff = 1.0f - std::exp(-invSr * 20.0f);
    sagState += sagCoeff * (drive - sagState);
    float g = 1.0f + sagState * 6.0f;
    return fastTanh(x * g) / fastTanh(g);
}

inline float DriveProcess(float x, float drive, int driveType,
                          float mixA, float mixB, float mixAmt,
                          float& sagState, float invSr,
                          float& reduxHold,
                          unsigned totalSamples,
                          const DriveCache& cache)
{
    if (drive <= 0.001f) return x;
    float pre = cache.preGain * x;
    float out;
    switch (driveType) {
        case 0:  out = driveSoft(pre); break;
        case 1:  out = driveAsym(pre, drive); break;
        case 2:  out = driveFold(pre, drive); break;
        case 3:  out = driveTanh(pre, drive); break;
        case 4:  out = driveSag(pre, drive, sagState, invSr); break;
        case 5: {
            float a, b;
            switch ((int)mixA) {
                case 0: a = driveSoft(pre); break;
                case 1: a = driveAsym(pre, drive); break;
                case 2: a = driveFold(pre, drive); break;
                case 3: a = driveTanh(pre, drive); break;
                case 4: a = driveSag(pre, drive, sagState, invSr); break;
                default: a = driveSoft(pre); break;
            }
            switch ((int)mixB) {
                case 0: b = driveSoft(pre); break;
                case 1: b = driveAsym(pre, drive); break;
                case 2: b = driveFold(pre, drive); break;
                case 3: b = driveTanh(pre, drive); break;
                case 4: b = driveSag(pre, drive, sagState, invSr); break;
                default: b = driveSoft(pre); break;
            }
            out = a * (1.0f - mixAmt) + b * mixAmt;
            break;
        }
        case 6: {
            float t = 1.0f - drive * 0.7f;
            out = std::clamp(pre / t, -1.0f, 1.0f) * t;
            break;
        }
        case 7: {
            float pt = 1.0f / (1.0f + drive * 2.0f);
            float nt = 1.0f / (1.0f + drive * 5.0f);
            out = (pre > 0.0f) ? pre / (1.0f + pre / pt)
                               : pre / (1.0f + (-pre) / nt);
            break;
        }
        case 8: {
            float g = 1.0f + drive * 11.0f;
            out = fastTanh(pre * g) / fastTanh(g);
            break;
        }
        case 9: {
            out = (pre > 0.0f) ? pre : 0.0f;
            out -= 0.5f * (1.0f - 1.0f / 3.14159f);
            break;
        }
        case 10: {
            out = fastSine(pre * 3.14159f);
            break;
        }
        case 11: {
            out = pre + 0.4f * pre * std::abs(pre);
            break;
        }
        case 12: {
            float t = 0.8f;
            out = std::clamp(pre * (1.0f + drive * 0.5f), -t, t) * 1.25f;
            break;
        }
        case 13: {
            out = std::abs(pre) - 0.5f * drive;
            break;
        }
        case 14: {
            int bits = 16 - (int)(drive * 12.0f + 0.5f);
            if (bits < 4) bits = 4;
            float sc = (float)(1 << (bits - 1));
            out = (float)((int32_t)(pre * sc + (pre >= 0.0f ? 0.5f : -0.5f))) / sc;
            break;
        }
        case 15: {
            if ((totalSamples & 3) == 0) reduxHold = pre;
            out = reduxHold;
            break;
        }
        default: out = driveSoft(pre); break;
    }
    return out * cache.postGain;
}

// ─── SVF ─────────────────────────────────────────────────────────────────────

struct SVFState {
    float low = 0.f, band = 0.f, high = 0.f;
    float gSmooth = 0.f, dSmooth = 0.f;
    float drive = 0.f;

    inline void update(float freqHz, float q, float drive, float sr) {
        this->drive = drive;
        float gT = 2.f * std::sin(3.14159265f * std::min(0.25f, freqHz / sr));
        float qC = std::clamp(q, 0.3f, 60.f);
        float dT = std::clamp(gT / qC, 0.f, 2.f);
        gSmooth += 0.001f * (gT - gSmooth);
        dSmooth += 0.001f * (dT - dSmooth);
    }
};

struct SVFStage {
    SVFState svf[8];

    inline float process(float in, float freq, float q,
                         int mode, float bandAmt, int slope,
                         float drive, float selfOsc, float sr)
    {
        if (freq < 1.f) return 0.f;

        int stages;
        if (mode >= 3) {
            stages = 2;
        } else {
            stages = slope + 1;
        }
        if (stages > 8) stages = 8;

        float x = in;
        for (int i = 0; i < stages; ++i) {
            svf[i].update(freq, q, drive, sr);
            float stageIn = x;
            if (i == 0 && selfOsc > 0.001f)
                stageIn += svf[i].band * selfOsc;
            float notch = stageIn - svf[i].dSmooth * svf[i].band;
            svf[i].low  += svf[i].gSmooth * svf[i].band;
            svf[i].high  = notch - svf[i].low;
            svf[i].band += svf[i].gSmooth * svf[i].high;
            if (svf[i].drive > 0.f)
                svf[i].band -= svf[i].drive
                    * svf[i].band * svf[i].band * svf[i].band;
            x = svf[i].low;
        }

        SVFState& last = svf[stages - 1];
        switch (mode) {
            case 0:  return last.low;
            case 1:  return last.band;
            case 2:  return last.high;
            case 3: {
                float h = slope / 7.f;
                float peak = in + h * 6.f * last.band;
                return in * (1.f - bandAmt) + peak * bandAmt;
            }
            case 4: {
                float d = slope / 7.f;
                float nch = in - d * last.band;
                return in * (1.f - bandAmt) + nch * bandAmt;
            }
            default: return last.low;
        }
    }
};

// ─── Ladder ──────────────────────────────────────────────────────────────────

struct LadderState {
    float s[4] = {0,0,0,0};
    float coeff = 0.f, coeffTarget = 0.f;

    inline float process(float in, float freq, float q,
                         int mode, float bandAmt, int slope,
                         float drive, float selfOsc, float sr)
    {
        if (freq < 1.f) return 0.f;

        int n = slope + 1;
        if (n > 4) n = 4;

        coeffTarget = 1.f - std::exp(-TWO_PI * freq / sr);
        coeff += 0.001f * (coeffTarget - coeff);

        float fb = q * 0.001f + selfOsc * 0.9f;
        float g  = 1.f + drive * 4.f;
        float x = in + s[n-1] * fb;

        for (int i = 0; i < n; ++i) {
            float a = x / (1.f + std::abs(x) * (g - 1.f));
            s[i] += coeff * (a - s[i]);
            x = s[i];
        }

        float out;
        switch (mode) {
            case 0:  out = s[n-1];           break;
            case 1:  out = s[n-2] - s[n-1];  break;
            case 2:  out = in - s[0];        break;
            default: out = s[n-1];
        }
        return in * (1.f - bandAmt) + out * bandAmt;
    }
};

// ─── Comb ────────────────────────────────────────────────────────────────────

struct CombState {
    static constexpr int MAX_DLY = 1024;
    float buf[MAX_DLY] = {};
    int idx = 0;
    float fbLp[8] = {};
    float fbCoeff = 0.f, fbCoeffTarget = 0.f;
    float dlySmooth = 0.f;

    inline float process(float in, float freq, float q,
                         int mode, float bandAmt, int slope,
                         float drive, float selfOsc, float sr)
    {
        float dms = 20.f - (freq / 3000.f) * 19.f;
        dms = std::clamp(dms, 1.f, 20.f);
        float dlyTarget = dms * 0.001f * sr;
        dlySmooth += 0.001f * (dlyTarget - dlySmooth);
        int dly = std::min((int)dlySmooth, MAX_DLY - 1);
        if (dly < 1) dly = 1;

        float lpFreq = freq * 2.f;
        fbCoeffTarget = 1.f - std::exp(-TWO_PI * lpFreq / sr);
        fbCoeff += 0.001f * (fbCoeffTarget - fbCoeff);

        float fb = std::clamp(q * 0.01f + selfOsc * 0.9f, 0.f, 0.95f);

        int readIdx = (idx + MAX_DLY - dly) % MAX_DLY;
        float delayed = buf[readIdx];

        int fbPoles = slope + 1;
        if (fbPoles > 8) fbPoles = 8;
        float fbSig = delayed;
        for (int i = 0; i < fbPoles; ++i) {
            fbLp[i] += fbCoeff * (fbSig - fbLp[i]);
            fbSig = fbLp[i];
        }

        if (drive > 0.001f) {
            float g = 1.f + drive * 6.f;
            fbSig = fbSig * g / (1.f + std::abs(fbSig * g));
        }

        buf[idx] = in + fbSig * fb;
        idx = (idx + 1) % MAX_DLY;

        float wet = buf[readIdx];
        float out;
        switch (mode) {
            case 0:  out = in + wet;  break;
            case 1:  out = wet;       break;
            case 2:  out = in - wet;  break;
            default: out = in + wet;
        }
        return in * (1.f - bandAmt) + out * bandAmt;
    }
};

// ─── Formant ─────────────────────────────────────────────────────────────────

struct FormantState {
    SVFState svf[3];

    inline float process(float in, float freq, float q,
                         int mode, float bandAmt, int slope,
                         float drive, float selfOsc, float sr)
    {
        if (freq < 1.f) return 0.f;

        float t = std::clamp(
            fastLog2(freq / 40.f) / LOG2_RANGE, 0.f, 1.f);
        float spread = (slope + 1.f) / 8.f;

        float fc[3] = {
            300.f  + t * 600.f  * spread,
            2800.f - t * 2000.f * spread,
            2400.f + t * 400.f  * spread,
        };

        int n = 1 + (int)(bandAmt * 2.f + 0.5f);
        if (n > 3) n = 3;

        float sum = 0.f;
        for (int i = 0; i < n; ++i) {
            svf[i].update(fc[i], q, drive, sr);
            float notch = in - svf[i].dSmooth * svf[i].band;
            svf[i].low  += svf[i].gSmooth * svf[i].band;
            svf[i].high  = notch - svf[i].low;
            svf[i].band += svf[i].gSmooth * svf[i].high;
            if (svf[i].drive > 0.f)
                svf[i].band -= svf[i].drive
                    * svf[i].band * svf[i].band * svf[i].band;
            sum += svf[i].band;
        }
        sum *= 0.5f;

        if (selfOsc > 0.001f)
            sum += svf[0].band * selfOsc * 0.5f
                 + svf[1].band * selfOsc * 0.3f;

        float lp = svf[0].low * 0.5f;
        float hp = (svf[0].high - svf[1].high) * 0.25f;
        switch (mode) {
            case 0:  sum = sum * 0.5f + lp * 0.5f; break;
            case 2:  sum = sum * 0.5f + hp * 0.5f; break;
            default: break;
        }
        return sum;
    }
};

// ─── F4 Shelf ────────────────────────────────────────────────────────────────

struct F4Shelf {
    float lpY = 0.f, hpY = 0.f;
    float coeff = 0.f, coeffTarget = 0.f;

    inline float process(float in, float freq, int mode,
                         float slopeAmt, float mix, float invSr)
    {
        if (freq < 1.f) return in;

        coeffTarget = 1.f - std::exp(-TWO_PI * freq * invSr);
        coeff += 0.001f * (coeffTarget - coeff);

        int poles = (mode <= 1) ? (1 + (int)(slopeAmt * 3.f + 0.5f)) : 1;
        if (poles > 4) poles = 4;

        float l = in;
        for (int i = 0; i < poles; ++i)
            l += coeff * (in - l);
        float h = in - l;

        float shaped;
        float depth = (mode >= 2) ? slopeAmt : 1.f;
        switch (mode) {
            case 0:  shaped = l;                    break;
            case 1:  shaped = h;                    break;
            case 2:  shaped = in + depth*(in - l);  break;
            case 3:  shaped = in - depth*(in - h);  break;
            default: shaped = in;
        }
        return in * (1.f - mix) + shaped * mix;
    }
};

// ─── One-Pole LP ─────────────────────────────────────────────────────────────

struct OnePoleLP {
    float y = 0.f, coeff = 0.f, coeffTarget = 0.f;
    inline void reset() { y = 0.f; coeff = 0.f; coeffTarget = 0.f; }
    inline float process(float x, float freq, float invSr) {
        coeffTarget = 1.f - std::exp(-TWO_PI * freq * invSr);
        coeff += 0.001f * (coeffTarget - coeff);
        y += coeff * (x - y);
        return y;
    }
};

// ─── One-Pole HP ─────────────────────────────────────────────────────────────

struct OnePoleHP {
    float y = 0.f, coeff = 0.f, coeffTarget = 0.f;
    inline void reset() { y = 0.f; coeff = 0.f; coeffTarget = 0.f; }
    inline float process(float x, float freq, float invSr) {
        coeffTarget = 1.f - std::exp(-TWO_PI * freq * invSr);
        coeff += 0.001f * (coeffTarget - coeff);
        y += coeff * (x - y);
        return x - y;
    }
};

// ─── F3EQ (peaking/notch) ───────────────────────────────────────────────────

struct F3EQ {
    float x1 = 0.0f, x2 = 0.0f, y1 = 0.0f, y2 = 0.0f;
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float cachedFreq = -1.0f, cachedRes = -1.0f;
    inline void reset() { x1 = x2 = y1 = y2 = 0.0f; }
    inline float process(float in, float freq, float res, float sr) {
        if (freq != cachedFreq || res != cachedRes) {
            cachedFreq = freq; cachedRes = res;
            float A = fastPow2(res * 12.0f / 20.0f);
            float w0 = TWO_PI * freq / sr;
            float cw = std::cos(w0), sw = std::sin(w0);
            float alpha = sw / 3.0f;
            float a0 = 1.0f + alpha / A;
            b0 = (1.0f + A * alpha) / a0;
            b1 = (-2.0f * cw) / a0;
            b2 = (1.0f - A * alpha) / a0;
            a1 = (-2.0f * cw) / a0;
            a2 = (1.0f - alpha / A) / a0;
        }
        float y = b0 * in + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
        x2 = x1; x1 = in; y2 = y1; y1 = y;
        return y;
    }
};

// ─── ADSR ────────────────────────────────────────────────────────────────────

struct EnvState {
    float level = 0.0f;
    unsigned stage = 4;
};

inline void EnvUpdate(EnvState& env, float atk, float dec, float sus, float rel, float sr) {
    switch (env.stage) {
        case 0: {
            float rate = (atk > 0.001f) ? (1.0f / (atk * sr)) : 1.0f;
            env.level += rate;
            if (env.level >= 1.0f) { env.level = 1.0f; env.stage = 1; }
            break;
        }
        case 1: {
            float rate = (dec > 0.002f) ? ((1.0f - sus) / (dec * sr)) : 1.0f;
            env.level -= rate;
            if (env.level <= sus) { env.level = sus; env.stage = (sus <= 0.0001f) ? 4 : 2; }
            break;
        }
        case 2: env.level = sus; break;
        case 3: {
            float rate = (rel > 0.002f) ? (1.0f / (rel * sr)) : 1.0f;
            env.level -= rate;
            if (env.level <= 0.0f) { env.level = 0.0f; env.stage = 4; }
            break;
        }
        case 4: env.level = 0.0f; break;
    }
}

inline void EnvTrigger(EnvState& env) { env.level = 0.0f; env.stage = 0; }
inline void EnvRelease(EnvState& env) { if (env.stage != 3 && env.stage != 4) env.stage = 3; }

// ─── Mod Source Resolver ─────────────────────────────────────────────────────

struct ModCtx {
    float vel, timePhase, note;
    float cOut, mOut, xmodOut, cTimesM, subOut, driveOut;
    float f1Fn, f2Fn;
    float f1LP, f1BP, f1HP, f2LP, f2BP, f2HP;
    float ampEnv, oscLfo;
    float cLfo, mLfo, subLfo;
    float modEnv1, modEnv2;
    float lfoOut, lfoClk;
};

inline float getModSource(int id, const ModCtx& ctx) {
    switch (id) {
        case 0:  return 0.0f;
        case 1:  return ctx.vel;
        case 2:  return ctx.timePhase;
        case 3:  return ctx.note;
        case 4:  return ctx.cOut;
        case 5:  return ctx.mOut;
        case 6:  return ctx.xmodOut;
        case 7:  return ctx.cTimesM;
        case 8:  return ctx.subOut;
        case 9:  return ctx.driveOut;
        case 10: return ctx.f1Fn;
        case 11: return ctx.f2Fn;
        case 12: return ctx.f1LP;
        case 13: return ctx.f1BP;
        case 14: return ctx.f1HP;
        case 15: return ctx.f2LP;
        case 16: return ctx.f2BP;
        case 17: return ctx.f2HP;
        case 18: return ctx.ampEnv;
        case 19: return ctx.oscLfo;
        case 20: return ctx.cLfo;
        case 21: return ctx.mLfo;
        case 22: return ctx.subLfo;
        case 23: return ctx.modEnv1;
        case 24: return ctx.modEnv2;
        case 25: return ctx.lfoOut;
        case 26: return ctx.lfoClk;
        default: return 0.0f;
    }
}

// ─── Width → Q ───────────────────────────────────────────────────────────────

inline float widthToQ(float w) {
    return 0.3f * std::exp(5.2983f * w);
}   
// ─── Xbuzz Voice ─────────────────────────────────────────────────────────────

class Xbuzz {
public:
    Xbuzz() {
        std::memset(param, 0, sizeof(param));
        param[kO1Shape] = 0.66f;  param[kO1Vol] = 1.0f;
        param[kO2Shape] = 0.66f;  param[kO2Vol] = 1.0f;
        param[kSubVol] = 0.5f;
        param[kNoiseFreq] = 2000.0f;
        param[kMode] = 0.0f;      param[kColor] = 0.5f;
        param[kInterval] = 12.0f;
        param[kF1On] = 1.0f;      param[kF1Freq] = 3000.0f;
        param[kF1Mode] = 0.0f;
        param[kF2On] = 0.0f;      param[kF2Freq] = 3000.0f;
        param[kF2Mode] = 0.0f;
        param[kF3Freq] = 12000.0f;
        param[kF3Freq2] = 12000.0f;
        param[kF4On] = 0.0f;
        param[kF4Freq] = 12000.0f;
        param[kF4Mix] = 1.0f;
        param[kAtk] = 0.001f;     param[kDec] = 0.3f;
        param[kSus] = 0.7f;       param[kRel] = 0.1f;
        param[kVol] = 1.0f;
        param[kGlide] = 0.03f;
        param[kMixDry] = 0.0f;    param[kMixF1] = 1.0f;
        param[kMixF2] = 1.0f;
        std::memcpy(paramBase, param, sizeof(param));
    }

    void set(unsigned i, float v) {
        if (i >= NUM_PARAMS || !std::isfinite(v)) return;
        param[i] = std::clamp(v, kLo[i], kHi[i]);
        paramBase[i] = param[i];
    }

    void noteOn(float n, float vel) {
        std::memcpy(param, paramBase, sizeof(param));
        note = std::clamp(n, 0.0f, 110.0f);
        velocity = std::clamp(vel, 0.0f, 1.0f);
        if (!hasNote) { glideNote = note; hasNote = true; }
        carrierPhase = 0.0f; modPhase = 0.0f; subPhase = 0.0f;
        slowPhase = 0.0f; sagState = 0.0f;
        lfoPhase = 0.0f;
        cPrev = mPrev = 0.0f;
        reduxHold = 0.0f;
        subLp.reset(); noiseHp.reset(); noiseLp.reset();
        f3a.reset(); f3b.reset(); f3c.reset();
        f3eq.reset(); f3eq2.reset();
        EnvTrigger(ampEnv);
        EnvTrigger(fmEnv);
        EnvTrigger(modEnv1);
        EnvTrigger(modEnv2);
        active = true; totalSamples = 0;
    }

    void noteOff() {
        EnvRelease(ampEnv);
        EnvRelease(fmEnv);
        EnvRelease(modEnv1);
        EnvRelease(modEnv2);
    }

    bool isActive() const { return active; }

    void render(float* out, unsigned frames,
                float bend = 0.0f, float sampleRate = 44100.0f)
    {
        if (!out || frames == 0) return;

        const float invSr = 1.0f / sampleRate;
        const float targetNote = note + bend;
        const float glideRate = (param[kGlide] > 0.001f)
            ? (1.0f / (param[kGlide] * sampleRate))
            : 1.0f;

        const bool f1Active  = param[kF1On] > 0.5f;
        const bool f2Active  = param[kMixF2] > 0.001f && param[kF2On] > 0.5f;
        const bool driveAct  = param[kDrive] > 0.001f;
        const bool postAct   = param[kPostDrv] > 0.001f;
        const bool subAct    = param[kSubVol] > 0.001f;
        const bool f4Active  = param[kF4On] > 0.5f;

        const float clkDiv = fastPow2(-param[kClkDiv]);

        for (unsigned i = 0; i < frames; ++i)
        {
            if (!active) { out[i] = 0.0f; continue; }

            std::memcpy(p, param, sizeof(p));

            // ── Apply mod from previous sample ──
            {
                for (int s = 0; s < 8; ++s) {
                    int base = (int)kM1Dst + s * 3;
                    float amt = p[base + 2];
                    if (std::abs(amt) < 0.001f) continue;
                    int dst = std::clamp((int)std::lround(p[base]), 0, NUM_PARAMS - 1);
                    int src = std::clamp((int)std::lround(p[base + 1]), 0, 26);
                    if (src == 0) continue;
                    float srcVal = getModSource(src, prevCtx);
                    if (p[kModPdAmt] > 0.001f) {
                        float normalized = (srcVal + 1.0f) * 0.5f;
                        normalized = pdWarpPhase(normalized, p[kModPdAmt], p[kModPdAsym], 0.0f);
                        srcVal = normalized * 2.0f - 1.0f;
                    }
                    if (dst == (int)kF1Freq || dst == (int)kF2Freq ||
                        dst == (int)kF3Freq || dst == (int)kF3Freq2 ||
                        dst == (int)kF4Freq)
                        p[dst] = std::clamp(p[dst] * fastPow2(srcVal * amt * 8.0f), kLo[dst], kHi[dst]);
                    else
                        p[dst] = std::clamp(p[dst] + srcVal * amt * (kHi[dst] - kLo[dst]) * 0.5f, kLo[dst], kHi[dst]);
                }
            }

            if (++totalSamples > (unsigned)(sampleRate * (p[kAtk] + p[kDec] + p[kRel] + 2.0f))) {
                active = false; out[i] = 0.0f; continue;
            }

            EnvUpdate(ampEnv, p[kAtk], p[kDec], p[kSus], p[kRel], sampleRate);
            if (ampEnv.stage == 4) { out[i] = 0.0f; continue; }

            EnvUpdate(modEnv1, p[kAtk1], p[kDec1], p[kSus1], p[kRel1], sampleRate);
            EnvUpdate(modEnv2, p[kAtk2], p[kDec2], p[kSus2], p[kRel2], sampleRate);

            // ── Glide ──
            if (std::abs(glideNote - targetNote) > 0.001f) {
                float diff = targetNote - glideNote;
                float step = std::min(std::abs(diff), glideRate * 12.0f);
                glideNote += (diff > 0.0f) ? step : -step;
            } else {
                glideNote = targetNote;
            }

            // ── Time + Slow phase ──
            timePhase += invSr * 0.25f;
            if (timePhase >= 1.0f) timePhase -= 1.0f;

            // ── LFO ──
            lfoPhase += p[kLfoRate] * invSr;
            if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;

            float lfoPh = lfoPhase;
            if (p[kLfoPdAmt] > 0.001f)
                lfoPh = pdWarpPhase(lfoPh, p[kLfoPdAmt], p[kLfoPdAsym], 0.0f);

            float lfoOut = lfoWave(lfoPh, p[kLfoWave]);
            float lfoClk = lfoWave(lfoPh * clkDiv, p[kLfoWave]);

            if (p[kLfoAsym] != 0.0f) {
                lfoOut = lfoOut * (1.0f + p[kLfoAsym]) - p[kLfoAsym];
                lfoClk = lfoClk * (1.0f + p[kLfoAsym]) - p[kLfoAsym];
            }
            if (p[kLfoShpAmt] > 0.001f) {
                lfoOut = ShaperTanh(lfoOut, p[kLfoShpAmt]);
                lfoClk = ShaperTanh(lfoClk, p[kLfoShpAmt]);
            }
            if (p[kLfoReset] > 0.5f) {
                lfoOut = 0.0f;
                lfoClk = 0.0f;
            }

            // ── Freqs ──
            const float carrierFreq = 440.0f * fastPow2((glideNote - 69.0f) / 12.0f);
            const float modFreq     = 440.0f * fastPow2((glideNote + p[kInterval] - 69.0f) / 12.0f)
                                       * fastPow2(p[kDetune] / 1200.0f);

            // ── FM Envelope ──
            EnvUpdate(fmEnv, p[kFmAtk], p[kFmDec], p[kFmSus], p[kFmRel], sampleRate);
            float fmEnvVal = fmEnv.level;

            // ── FM Source ──
            int fmSrc = (int)std::lround(p[kFmSrc]);
            float fmSrcVal = 0.0f;
            if (fmSrc == 19) {
                fmSrcVal = fastSine(slowPhase * TWO_PI);
            } else if (fmSrc == 2) {
                fmSrcVal = timePhase;
            } else if (fmSrc != 0) {
                fmSrcVal = 0.0f;
            }

            // ── Modulator phase (with FM feedback) ──
            float mFb = p[kFmFb] * cPrev;
            float modDt = modFreq * invSr * (1.0f + mFb);
            modPhase += modDt;
            if (modPhase >= 1.0f) modPhase -= 1.0f;

            // ── OSC2 (modulator) ──
            float mRaw = OscPHD(modPhase,
                p[kO2Shape], p[kO2Asym],
                (int)std::lround(p[kO2ShpT]), p[kO2ShpAmt],
                p[kO2PdAmt], p[kO2PdAsym],
                 getPdVal((int)std::lround(p[kO2PdSrc]), mPrev, clkDiv));
            mPrev = mRaw;

            // ── Carrier phase (with FM) ──
            float fmSrcResolved = fmSrcVal;
            if (fmSrc == 5)       fmSrcResolved = mRaw;
            else if (fmSrc == 4)  fmSrcResolved = cPrev;
            else if (fmSrc == 18) fmSrcResolved = ampEnv.level;
            else if (fmSrc == 3)  fmSrcResolved = glideNote / 127.0f;
            else if (fmSrc == 1)  fmSrcResolved = velocity;
            else if (fmSrc == 20) fmSrcResolved = fastSine(carrierPhase * TWO_PI * clkDiv);
            else if (fmSrc == 21) fmSrcResolved = fastSine(modPhase * TWO_PI * clkDiv);
            else if (fmSrc == 22) fmSrcResolved = fastSine(subPhase * TWO_PI * clkDiv);

            bool periodic = (fmSrc == 2 || fmSrc == 19 || fmSrc == 20 || fmSrc == 21 || fmSrc == 22);
            float fmFreqMul = periodic ? fastPow2(p[kFmIntvl] / 12.0f) : 1.0f;

            float fmAmt = fmSrcResolved * fmFreqMul * fmEnvVal * p[kFmIdx];
            fmAmt += p[kFmFb] * cPrev;

            float carDt = carrierFreq * invSr * (1.0f + fmAmt);
            carrierPhase += carDt;
            if (carrierPhase >= 1.0f) {
                carrierPhase -= 1.0f;
                if (p[kSync] > 0.001f) modPhase *= (1.0f - p[kSync]);
            }

            // ── Slow phase (Osc LFO) ──
            slowPhase += carDt * clkDiv;
            if (slowPhase >= 1.0f) slowPhase -= 1.0f;

            // ── OSC1 (carrier) ──
            float cRaw = OscPHD(carrierPhase,
                p[kO1Shape], p[kO1Asym],
                (int)std::lround(p[kO1ShpT]), p[kO1ShpAmt],
                p[kO1PdAmt], p[kO1PdAsym],
                 getPdVal((int)std::lround(p[kO1PdSrc]), mPrev, clkDiv));
            cPrev = cRaw;

            // ── Volumes ──
            float cLv = cRaw * p[kO1Vol];
            float mLv = mRaw * p[kO2Vol];

            // ── Noise ──
            float noiseOut = 0.0f;
            if (p[kNoiseVol] > 0.001f) {
                float white = (float)(rand() & 0xFFFF) / 32768.0f - 1.0f;
                float filt = p[kNoiseFilter];
                if (std::abs(filt) < 0.01f) {
                    noiseOut = white * p[kNoiseVol];
                } else if (filt > 0.0f) {
                    float hp = noiseHp.process(white, p[kNoiseFreq], invSr);
                    noiseOut = (white * (1.0f - filt) + hp * filt) * p[kNoiseVol];
                } else {
                    float lp = noiseLp.process(white, p[kNoiseFreq], invSr);
                    noiseOut = (white * (1.0f + filt) + lp * (-filt)) * p[kNoiseVol];
                }
            }

            // ── Xmod ──
            float xmodOut = Xmod((int)std::lround(p[kMode]), cLv, mLv, p[kColor]);

            // ── Sub ──
            float subOut = 0.0f;
            if (subAct) {
                float subFreq = carrierFreq * (p[kSubOct] > 0.5f ? 0.25f : 0.5f);
                subPhase += subFreq * invSr;
                if (subPhase >= 1.0f) subPhase -= 1.0f;

                float subPdVal = getPdVal((int)std::lround(p[kSubPdSrc]), mPrev, clkDiv);
                float subRaw = OscPHD(subPhase, p[kSubShape], p[kSubAsym],
                                      0, p[kSubShpAmt],
                                      p[kSubPdAmt], p[kSubPdAsym], subPdVal);
                subOut = subLp.process(subRaw, p[kSubLPFq], invSr) * p[kSubVol];
            }

            // ── Main Drive ──
            float mainSig = xmodOut + noiseOut;
            if (driveAct) {
                float drvAmt = p[kDrive];
                drvAmt += p[kVelDrv] * velocity * 0.5f;
                if (p[kCutPre] > 0.001f) {
                    float cutNorm = std::clamp(
                        fastLog2(std::max(p[kF3Freq], 20.0f) / 20.0f) / 9.23f,
                        0.0f, 1.0f);
                    drvAmt *= (1.0f - p[kCutPre] + p[kCutPre] * cutNorm);
                }
                driveCache.update(std::clamp(drvAmt, 0.0f, 1.0f), (int)std::lround(p[kDrvType]));
                mainSig = DriveProcess(mainSig, std::clamp(drvAmt, 0.0f, 1.0f),
                                       (int)std::lround(p[kDrvType]),
                                       p[kDrvMixA], p[kDrvMixB], p[kDrvMix],
                                       sagState, invSr,
                                       reduxHold, totalSamples,
                                       driveCache);
            }

            // ── F1 ──
            float f1Out = 0.0f;
            if (f1Active) {
                int f1Type = (int)std::lround(p[kF1Type]);
                float q1 = widthToQ(p[kF1Width]);
                int mode1 = (int)std::lround(p[kF1Mode]);
                int slope1 = (int)std::lround(p[kF1Slope]);
                switch (f1Type) {
                    case 0: f1Out = svf1.process(mainSig, p[kF1Freq], q1,
                                mode1, p[kF1Band], slope1,
                                p[kF1Drv], p[kF1Ring], sampleRate); break;
                    case 1: f1Out = lad1.process(mainSig, p[kF1Freq], q1,
                                mode1, p[kF1Band], slope1,
                                p[kF1Drv], p[kF1Ring], sampleRate); break;
                    case 2: f1Out = cmb1.process(mainSig, p[kF1Freq], q1,
                                mode1, p[kF1Band], slope1,
                                p[kF1Drv], p[kF1Ring], sampleRate); break;
                    case 3: f1Out = frm1.process(mainSig, p[kF1Freq], q1,
                                mode1, p[kF1Band], slope1,
                                p[kF1Drv], p[kF1Ring], sampleRate); break;
                }
            }

            // ── F2 ──
            float f2Out = 0.0f;
            if (f2Active) {
                int f2Type = (int)std::lround(p[kF2Type]);
                float q2 = widthToQ(p[kF2Width]);
                int mode2 = (int)std::lround(p[kF2Mode]);
                int slope2 = (int)std::lround(p[kF2Slope]);
                float f2In = f1Out * (1.0f - p[kF2SerPar])
                           + mainSig * p[kF2SerPar];
                switch (f2Type) {
                    case 0: f2Out = svf2.process(f2In, p[kF2Freq], q2,
                                mode2, p[kF2Band], slope2,
                                p[kF2Drv], p[kF2Ring], sampleRate); break;
                    case 1: f2Out = lad2.process(f2In, p[kF2Freq], q2,
                                mode2, p[kF2Band], slope2,
                                p[kF2Drv], p[kF2Ring], sampleRate); break;
                    case 2: f2Out = cmb2.process(f2In, p[kF2Freq], q2,
                                mode2, p[kF2Band], slope2,
                                p[kF2Drv], p[kF2Ring], sampleRate); break;
                    case 3: f2Out = frm2.process(f2In, p[kF2Freq], q2,
                                mode2, p[kF2Band], slope2,
                                p[kF2Drv], p[kF2Ring], sampleRate); break;
                }
            }

            // ── Normalization ──
            const int normMode = (int)std::lround(p[kNorm]);
            const float q1n = widthToQ(p[kF1Width]);
            const float q2n = widthToQ(p[kF2Width]);
            const float drv = std::clamp(p[kDrive], 0.0f, 1.0f);
            float g1 = 1.0f, g2 = 1.0f;
            switch (normMode) {
                case 1: g1 = 1.0f / std::max(1.0f, std::sqrt(q1n));
                        g2 = 1.0f / std::max(1.0f, std::sqrt(q2n)); break;
                case 2: g1 = 1.0f / std::max(1.0f, q1n);
                        g2 = 1.0f / std::max(1.0f, q2n); break;
                case 3: g1 = 1.0f / (1.0f + 0.3f * std::log(std::max(1.0f, q1n)));
                        g2 = 1.0f / (1.0f + 0.3f * std::log(std::max(1.0f, q2n))); break;
                case 4: g1 = 1.0f / (1.0f + 0.05f * q1n);
                        g2 = 1.0f / (1.0f + 0.05f * q2n); break;
                case 5: g1 = 1.0f / (1.0f + drv * std::sqrt(q1n));
                        g2 = 1.0f / (1.0f + drv * std::sqrt(q2n)); break;
                default: break;
            }
            f1Out *= g1;
            f2Out *= g2;

            // ── Mixer ──
            float mixed = mainSig * p[kMixDry]
                        + subOut  * p[kMixSub]
                        + f1Out   * p[kMixF1]
                        + f2Out   * p[kMixF2];

            // ── Post Drive ──
            if (postAct) {
                driveCache.update(p[kPostDrv], (int)std::lround(p[kPostType]));
                mixed = DriveProcess(mixed, p[kPostDrv],
                                      (int)std::lround(p[kPostType]),
                                      p[kDrvMixA], p[kDrvMixB], p[kDrvMix],
                                      sagState, invSr,
                                      reduxHold, totalSamples,
                                      driveCache);
            }

            // ── F4 ──
            if (f4Active) {
                mixed = f4.process(mixed, p[kF4Freq],
                    (int)std::lround(p[kF4Mode]),
                    p[kF4Slope], p[kF4Mix], invSr);
            }

            // ── Amp ──
            mixed *= ampEnv.level * p[kVol] * velocity;

            // ── F3: 3×LP + 2 peak/notch ──
            const float f3Freq = std::clamp(p[kF3Freq], 20.0f, 12000.0f);
            const float f3Freq2 = std::clamp(p[kF3Freq2], 20.0f, 12000.0f);
            mixed = f3a.process(mixed, f3Freq, invSr);
            mixed = f3b.process(mixed, f3Freq, invSr);
            mixed = f3c.process(mixed, f3Freq, invSr);
            if (std::abs(p[kF3Res]) > 0.001f)
                mixed = f3eq.process(mixed, f3Freq, p[kF3Res], sampleRate);
            if (std::abs(p[kF3Res2]) > 0.001f)
                mixed = f3eq2.process(mixed, f3Freq2, p[kF3Res2], sampleRate);

            // ── Store sources for next sample ──
            {
                ModCtx ctx;
                ctx.vel = velocity;
                ctx.timePhase = timePhase;
                ctx.note = glideNote / 127.0f;
                ctx.cOut = cRaw;
                ctx.mOut = mRaw;
                ctx.xmodOut = xmodOut;
                ctx.cTimesM = cRaw * mRaw;
                ctx.subOut = subOut;
                ctx.driveOut = mainSig;
                ctx.f1Fn = std::clamp(p[kF1Freq] / 3000.0f, 0.0f, 1.0f);
                ctx.f2Fn = std::clamp(p[kF2Freq] / 3000.0f, 0.0f, 1.0f);
                ctx.f1LP = svf1.svf[std::clamp((int)std::lround(p[kF1Slope]), 0, 7)].low;
                ctx.f1BP = svf1.svf[std::clamp((int)std::lround(p[kF1Slope]), 0, 7)].band;
                ctx.f1HP = svf1.svf[std::clamp((int)std::lround(p[kF1Slope]), 0, 7)].high;
                ctx.f2LP = svf2.svf[std::clamp((int)std::lround(p[kF2Slope]), 0, 7)].low;
                ctx.f2BP = svf2.svf[std::clamp((int)std::lround(p[kF2Slope]), 0, 7)].band;
                ctx.f2HP = svf2.svf[std::clamp((int)std::lround(p[kF2Slope]), 0, 7)].high;
                ctx.ampEnv = ampEnv.level;
                ctx.oscLfo = fastSine(slowPhase * TWO_PI);
                ctx.cLfo = fastSine(carrierPhase * TWO_PI * clkDiv);
                ctx.mLfo = fastSine(modPhase * TWO_PI * clkDiv);
                ctx.subLfo = fastSine(subPhase * TWO_PI * clkDiv);
                ctx.modEnv1 = modEnv1.level;
                ctx.modEnv2 = modEnv2.level;
                ctx.lfoOut = lfoOut;
                ctx.lfoClk = lfoClk;
                prevCtx = ctx;
            }

            out[i] = std::isfinite(mixed) ? std::clamp(mixed, -1.0f, 1.0f) : 0.0f;
        }
    }

private:
    inline float getPdVal(int src, float mPrev, float clkDiv) {
        switch (src) {
            case 3:  return mPrev;
            case 19: return fastSine(slowPhase * TWO_PI);
            case 2:  return timePhase;
            case 1:  return velocity;
            case 18: return ampEnv.level;
            case 4:  return cPrev;
            case 5:  return mPrev;
            case 23: return modEnv1.level;
            case 24: return modEnv2.level;
            case 25: return lfoWave(lfoPhase, p[kLfoWave]);
            case 26: return lfoWave(lfoPhase * clkDiv, p[kLfoWave]);
            default: return 0.0f;
        }
    }

    float param[NUM_PARAMS];
    float paramBase[NUM_PARAMS];
    float p[NUM_PARAMS];
    ModCtx prevCtx = {};

    float carrierPhase = 0.0f, modPhase = 0.0f, subPhase = 0.0f;
    float slowPhase = 0.0f;
    float cPrev = 0.0f, mPrev = 0.0f;
    float note = 48.0f, glideNote = 48.0f;
    bool hasNote = false;
    float velocity = 0.8f;
    bool active = false;
    unsigned totalSamples = 0;
    float timePhase = 0.0f;
    float sagState = 0.0f;
    float lfoPhase = 0.0f;
    float reduxHold = 0.0f;

    EnvState ampEnv;
    EnvState fmEnv;
    EnvState modEnv1;
    EnvState modEnv2;
    SVFStage     svf1, svf2;
    LadderState  lad1, lad2;
    CombState    cmb1, cmb2;
    FormantState frm1, frm2;
    F4Shelf      f4;
    OnePoleLP    f3a, f3b, f3c;
    F3EQ         f3eq, f3eq2;
    DriveCache   driveCache;
    OnePoleLP    subLp;
    OnePoleHP    noiseHp;
    OnePoleLP    noiseLp;
};

} // namespace xbuzz
#endif // XBUZZ_DSP_H   
