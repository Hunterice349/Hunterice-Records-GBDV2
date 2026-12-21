#pragma once

#include <algorithm>
#include <cmath>

namespace gbdv::dsp
{
// Downward-expander gain reduction in dB. A zero range or 1:1 ratio is unity.
inline float expanderGainDb (float levelDb, float thresholdDb, float ratio, float rangeDb) noexcept
{
    const float safeRatio = std::max (1.0f, ratio);
    const float safeRange = std::max (0.0f, rangeDb);
    if (levelDb >= thresholdDb || safeRange <= 0.0f || safeRatio <= 1.0f)
        return 0.0f;
    return std::max (-safeRange, (levelDb - thresholdDb) * (safeRatio - 1.0f));
}

// RBJ peaking-EQ biquad helpers.
struct BiquadCoefficients { float b0=1.0f, b1=0.0f, b2=0.0f, a1=0.0f, a2=0.0f; };
struct BiquadState { float x1=0.0f, x2=0.0f, y1=0.0f, y2=0.0f; };
// RBJ constant-skirt-gain notch biquad. Q controls notch width; larger values are narrower.
inline BiquadCoefficients makeNotchEq (float sampleRate, float frequency, float q) noexcept
{
    BiquadCoefficients c;
    if (!std::isfinite (sampleRate) || sampleRate < 1000.0f || !std::isfinite (frequency) || !std::isfinite (q)) return c;
    const float sr = std::clamp (sampleRate, 1000.0f, 768000.0f);
    const float f = std::clamp (frequency, 10.0f, sr * 0.45f);
    const float safeQ = std::clamp (q, 0.1f, 30.0f);
    const float w = 6.28318530718f * f / sr;
    const float cosine = std::cos (w);
    const float alpha = std::sin (w) / (2.0f * safeQ);
    const float a0 = 1.0f + alpha;
    c.b0 = 1.0f / a0;
    c.b1 = -2.0f * cosine / a0;
    c.b2 = 1.0f / a0;
    c.a1 = c.b1;
    c.a2 = (1.0f - alpha) / a0;
    return c;
}

inline BiquadCoefficients makePeakingEq (float sampleRate, float frequency, float q, float gainDb) noexcept
{
    BiquadCoefficients c;
    if (!std::isfinite(sampleRate) || sampleRate < 1000.0f || !std::isfinite(frequency) || !std::isfinite(q) || !std::isfinite(gainDb)) return c;
    const float sr=std::clamp(sampleRate,1000.0f,768000.0f), f=std::clamp(frequency,10.0f,sr*0.45f);
    const float safeQ=std::clamp(q,0.1f,18.0f), A=std::pow(10.0f,std::clamp(gainDb,-24.0f,24.0f)/40.0f);
    const float w=6.28318530718f*f/sr, cs=std::cos(w), alpha=std::sin(w)/(2.0f*safeQ), a0=1.0f+alpha/A;
    c.b0=(1.0f+alpha*A)/a0; c.b1=(-2.0f*cs)/a0; c.b2=(1.0f-alpha*A)/a0; c.a1=(-2.0f*cs)/a0; c.a2=(1.0f-alpha/A)/a0;
    return c;
}
// RBJ low/high shelving biquads. S is the shelf slope (0.1..1.0).
inline BiquadCoefficients makeLowShelf (float sampleRate, float frequency, float slope, float gainDb) noexcept
{
    BiquadCoefficients c;
    if (!std::isfinite (sampleRate) || sampleRate < 1000.0f || !std::isfinite (frequency) || !std::isfinite (slope) || !std::isfinite (gainDb)) return c;
    const float sr = std::clamp (sampleRate, 1000.0f, 768000.0f), f = std::clamp (frequency, 10.0f, sr * 0.45f);
    const float S = std::clamp (slope, 0.1f, 1.0f), A = std::pow (10.0f, std::clamp (gainDb, -24.0f, 24.0f) / 40.0f);
    const float w = 6.28318530718f * f / sr, cs = std::cos (w), sn = std::sin (w);
    const float alpha = 0.5f * sn * std::sqrt ((A + 1.0f / A) * (1.0f / S - 1.0f) + 2.0f), beta = 2.0f * std::sqrt (A) * alpha;
    const float a0 = (A + 1.0f) + (A - 1.0f) * cs + beta;
    c.b0 = A * ((A + 1.0f) - (A - 1.0f) * cs + beta) / a0;
    c.b1 = 2.0f * A * ((A - 1.0f) - (A + 1.0f) * cs) / a0;
    c.b2 = A * ((A + 1.0f) - (A - 1.0f) * cs - beta) / a0;
    c.a1 = -2.0f * ((A - 1.0f) + (A + 1.0f) * cs) / a0;
    c.a2 = ((A + 1.0f) + (A - 1.0f) * cs - beta) / a0;
    return c;
}
inline BiquadCoefficients makeHighShelf (float sampleRate, float frequency, float slope, float gainDb) noexcept
{
    BiquadCoefficients c;
    if (!std::isfinite (sampleRate) || sampleRate < 1000.0f || !std::isfinite (frequency) || !std::isfinite (slope) || !std::isfinite (gainDb)) return c;
    const float sr = std::clamp (sampleRate, 1000.0f, 768000.0f), f = std::clamp (frequency, 10.0f, sr * 0.45f);
    const float S = std::clamp (slope, 0.1f, 1.0f), A = std::pow (10.0f, std::clamp (gainDb, -24.0f, 24.0f) / 40.0f);
    const float w = 6.28318530718f * f / sr, cs = std::cos (w), sn = std::sin (w);
    const float alpha = 0.5f * sn * std::sqrt ((A + 1.0f / A) * (1.0f / S - 1.0f) + 2.0f), beta = 2.0f * std::sqrt (A) * alpha;
    const float a0 = (A + 1.0f) - (A - 1.0f) * cs + beta;
    c.b0 = A * ((A + 1.0f) + (A - 1.0f) * cs + beta) / a0;
    c.b1 = -2.0f * A * ((A - 1.0f) + (A + 1.0f) * cs) / a0;
    c.b2 = A * ((A + 1.0f) + (A - 1.0f) * cs - beta) / a0;
    c.a1 = 2.0f * ((A - 1.0f) - (A + 1.0f) * cs) / a0;
    c.a2 = ((A + 1.0f) - (A - 1.0f) * cs - beta) / a0;
    return c;
}

inline float processBiquad (float x, const BiquadCoefficients& c, BiquadState& s) noexcept
{
    if (!std::isfinite(x)) { s={}; return 0.0f; }
    const float y=c.b0*x+c.b1*s.x1+c.b2*s.x2-c.a1*s.y1-c.a2*s.y2;
    s.x2=s.x1; s.x1=x; s.y2=s.y1; s.y1=std::isfinite(y)?std::clamp(y,-64.0f,64.0f):0.0f; return s.y1;
}

inline BiquadCoefficients makeButterworthLowPass (float sampleRate, float frequency) noexcept
{
    BiquadCoefficients c;
    if (!std::isfinite (sampleRate) || sampleRate < 1000.0f || !std::isfinite (frequency)) return c;
    const float sr = std::clamp (sampleRate, 1000.0f, 768000.0f), f = std::clamp (frequency, 5.0f, sr * 0.45f);
    constexpr float q = 0.70710678118f;
    const float w = 6.28318530718f * f / sr, cs = std::cos (w), alpha = std::sin (w) / (2.0f * q), a0 = 1.0f + alpha;
    c.b0 = (1.0f - cs) * 0.5f / a0; c.b1 = (1.0f - cs) / a0; c.b2 = c.b0;
    c.a1 = -2.0f * cs / a0; c.a2 = (1.0f - alpha) / a0;
    return c;
}
inline BiquadCoefficients makeButterworthHighPass (float sampleRate, float frequency) noexcept
{
    BiquadCoefficients c;
    if (!std::isfinite (sampleRate) || sampleRate < 1000.0f || !std::isfinite (frequency)) return c;
    const float sr = std::clamp (sampleRate, 1000.0f, 768000.0f), f = std::clamp (frequency, 5.0f, sr * 0.45f);
    constexpr float q = 0.70710678118f;
    const float w = 6.28318530718f * f / sr, cs = std::cos (w), alpha = std::sin (w) / (2.0f * q), a0 = 1.0f + alpha;
    c.b0 = (1.0f + cs) * 0.5f / a0; c.b1 = -(1.0f + cs) / a0; c.b2 = c.b0;
    c.a1 = -2.0f * cs / a0; c.a2 = (1.0f - alpha) / a0;
    return c;
}

// Stable one-pole low-pass coefficient and sample update used by the 6 dB/oct high-pass.
inline float onePoleLowpassCoefficient (float cutoffHz, float sampleRate) noexcept
{
    if (!std::isfinite(cutoffHz) || !std::isfinite(sampleRate) || sampleRate < 1000.0f) return 0.0f;
    const float cutoff = std::clamp(cutoffHz, 5.0f, sampleRate * 0.45f);
    return std::clamp (1.0f - std::exp (-6.28318530718f * cutoff / sampleRate), 0.0f, 1.0f);
}
inline float onePoleLowpassSample (float input, float coefficient, float& state) noexcept
{
    if (!std::isfinite(input) || !std::isfinite(coefficient)) { state = 0.0f; return 0.0f; }
    const float x = std::clamp(input, -64.0f, 64.0f);
    state += std::clamp(coefficient, 0.0f, 1.0f) * (x - state);
    state = std::isfinite(state) ? std::clamp(state, -64.0f, 64.0f) : 0.0f;
    return state;
}

// Positive compressor gain-reduction amount in dB, with a continuous soft knee.
// Complementary one-pole tilt EQ around a fixed 1 kHz pivot.
inline float tiltEqSample (float input, float lowState, float tiltDb) noexcept
{
    if (!std::isfinite(input) || !std::isfinite(lowState) || !std::isfinite(tiltDb)) return 0.0f;
    const float half = std::clamp(tiltDb, -12.0f, 12.0f) * 0.5f;
    const float lo = std::pow(10.0f, -half / 20.0f), hi = std::pow(10.0f, half / 20.0f);
    const float x = std::clamp(input, -64.0f, 64.0f), low = std::clamp(lowState, -64.0f, 64.0f);
    const float y = low * lo + (x - low) * hi;
    return std::isfinite(y) ? std::clamp(y, -64.0f, 64.0f) : 0.0f;
}

// Mid/side width: 100% is transparent, 0% collapses to mono, 200% doubles side.
struct StereoPair { float left, right; };
inline StereoPair stereoWidenerSample (float left, float right, float widthPercent) noexcept
{
    if (!std::isfinite (left) || !std::isfinite (right) || !std::isfinite (widthPercent)) return { 0.0f, 0.0f };
    const float l = std::clamp (left, -64.0f, 64.0f), r = std::clamp (right, -64.0f, 64.0f);
    const float mid = 0.5f * (l + r), side = 0.5f * (l - r) * (std::clamp (widthPercent, 0.0f, 200.0f) * 0.01f);
    const float outL = mid + side, outR = mid - side;
    return { std::isfinite (outL) ? std::clamp (outL, -64.0f, 64.0f) : 0.0f,
             std::isfinite (outR) ? std::clamp (outR, -64.0f, 64.0f) : 0.0f };
}

// Low-frequency mono fold: attenuates only the low-band side component.
inline StereoPair bassMonoSample (float left, float right, float lowLeft, float lowRight, float amountPercent) noexcept
{
    if (! std::isfinite (left) || ! std::isfinite (right) || ! std::isfinite (lowLeft)
        || ! std::isfinite (lowRight) || ! std::isfinite (amountPercent))
        return { 0.0f, 0.0f };
    const float amount = std::clamp (amountPercent, 0.0f, 100.0f) * 0.01f;
    const float lowSide = 0.5f * (std::clamp (lowLeft, -64.0f, 64.0f) - std::clamp (lowRight, -64.0f, 64.0f));
    const float l = std::clamp (left, -64.0f, 64.0f) - amount * lowSide;
    const float r = std::clamp (right, -64.0f, 64.0f) + amount * lowSide;
    return { std::isfinite (l) ? std::clamp (l, -64.0f, 64.0f) : 0.0f,
             std::isfinite (r) ? std::clamp (r, -64.0f, 64.0f) : 0.0f };
}

// Stereo Auto-Pan gain curves. 0% depth is transparent; 180 degrees alternates channels.
inline StereoPair autoPanGains (float phaseRadians, float depthPercent, float stereoPhaseDegrees) noexcept
{
    if (!std::isfinite (phaseRadians) || !std::isfinite (depthPercent) || !std::isfinite (stereoPhaseDegrees)) return { 1.0f, 1.0f };
    const float depth = std::clamp (depthPercent, 0.0f, 100.0f) * 0.01f;
    const float spread = std::clamp (stereoPhaseDegrees, 0.0f, 180.0f) * (3.14159265359f / 180.0f);
    const float leftLfo = 0.5f + 0.5f * std::sin (phaseRadians);
    const float rightLfo = 0.5f + 0.5f * std::sin (phaseRadians + spread);
    return { std::clamp (1.0f - depth * leftLfo, 0.0f, 1.0f),
             std::clamp (1.0f - depth * rightLfo, 0.0f, 1.0f) };
}

// TPT state-variable band-pass used by the envelope-controlled Auto-Wah.
inline float autoWahBandpassSample (float input, float cutoffHz, float resonance, float sampleRate, float& integrator1, float& integrator2) noexcept
{
    if (!std::isfinite (input) || !std::isfinite (cutoffHz) || !std::isfinite (resonance) || !std::isfinite (sampleRate) || sampleRate < 1000.0f)
    { integrator1 = integrator2 = 0.0f; return 0.0f; }
    const float sr = std::clamp (sampleRate, 1000.0f, 768000.0f);
    const float cutoff = std::clamp (cutoffHz, 20.0f, sr * 0.40f);
    const float q = std::clamp (resonance, 0.5f, 8.0f);
    const float g = std::tan (3.14159265359f * cutoff / sr), k = 1.0f / q;
    const float a1 = 1.0f / (1.0f + g * (g + k));
    const float v3 = std::clamp (input, -64.0f, 64.0f) - integrator2;
    const float v1 = a1 * (integrator1 + g * v3), v2 = integrator2 + g * v1;
    integrator1 = std::clamp (2.0f * v1 - integrator1, -64.0f, 64.0f);
    integrator2 = std::clamp (2.0f * v2 - integrator2, -64.0f, 64.0f);
    return std::isfinite (v1) ? std::clamp (v1, -64.0f, 64.0f) : 0.0f;
}

// Linked split-band de-esser gain. Reduction is bounded to 18 dB.
inline float deEsserGain (float detectorLevel, float thresholdDb, float amountDb) noexcept
{
    if (!std::isfinite (detectorLevel) || !std::isfinite (thresholdDb) || !std::isfinite (amountDb)) return 1.0f;
    const float levelDb = detectorLevel > 1.0e-9f ? 20.0f * std::log10 (detectorLevel) : -180.0f;
    const float reductionDb = std::clamp ((levelDb - std::clamp (thresholdDb, -60.0f, 0.0f)) * 0.75f,
                                          0.0f, std::clamp (amountDb, 0.0f, 18.0f));
    return std::pow (10.0f, -reductionDb / 20.0f);
}

// Sine-carrier ring modulation sample helper.
inline float ringModulatorSample (float input, float carrier) noexcept
{
    if (!std::isfinite (input) || !std::isfinite (carrier)) return 0.0f;
    return std::clamp (input, -64.0f, 64.0f) * std::clamp (carrier, -1.0f, 1.0f);
}

// Symmetric mid-tread quantizer for a bounded bit-depth reducer.
inline float bitcrusherQuantize (float input, float bitDepth) noexcept
{
    if (!std::isfinite (input) || !std::isfinite (bitDepth)) return 0.0f;
    const int bits = static_cast<int> (std::round (std::clamp (bitDepth, 4.0f, 16.0f)));
    const float levels = static_cast<float> ((1 << (bits - 1)) - 1);
    const float bounded = std::clamp (input, -1.0f, 1.0f);
    return std::clamp (std::round (bounded * levels) / levels, -1.0f, 1.0f);
}

// Modulated low-pass cutoff: LFO and envelope move the base frequency by up to +/-2 octaves.
inline float autoFilterCutoffHz (float baseHz, float lfo, float envelope, float lfoDepthPercent, float envelopeAmountPercent, float sampleRate) noexcept
{
    if (!std::isfinite (baseHz) || !std::isfinite (lfo) || !std::isfinite (envelope) || !std::isfinite (lfoDepthPercent) || !std::isfinite (envelopeAmountPercent) || !std::isfinite (sampleRate) || sampleRate < 1000.0f) return 1000.0f;
    const float maximum = std::min (18000.0f, sampleRate * 0.40f);
    const float base = std::clamp (baseHz, 30.0f, maximum);
    const float lfoOctaves = std::clamp (lfo, -1.0f, 1.0f) * std::clamp (lfoDepthPercent, 0.0f, 100.0f) * 0.02f;
    const float envOctaves = std::clamp (envelope, 0.0f, 1.0f) * std::clamp (envelopeAmountPercent, -100.0f, 100.0f) * 0.02f;
    const float cutoff = base * std::pow (2.0f, lfoOctaves + envOctaves);
    return std::isfinite (cutoff) ? std::clamp (cutoff, 30.0f, maximum) : base;
}

// Attack and sustain use independent envelope slopes. Gain is bounded to +/-12 dB.
inline float transientShaperGainDb (float fastEnvelope, float slowEnvelope,
                                    float attackPercent, float sustainPercent) noexcept
{
    if (!std::isfinite (fastEnvelope) || !std::isfinite (slowEnvelope)
        || !std::isfinite (attackPercent) || !std::isfinite (sustainPercent))
        return 0.0f;
    const float fast = std::clamp (fastEnvelope, 0.0f, 64.0f);
    const float slow = std::clamp (slowEnvelope, 0.0f, 64.0f);
    const float denominator = std::max ({ fast, slow, 0.001f });
    const float attackComponent = std::clamp ((fast - slow) / denominator, 0.0f, 1.0f);
    const float sustainComponent = std::clamp ((slow - fast) / denominator, 0.0f, 1.0f);
    const float attack = std::clamp (attackPercent, -100.0f, 100.0f) * 0.01f;
    const float sustain = std::clamp (sustainPercent, -100.0f, 100.0f) * 0.01f;
    const float gainDb = 12.0f * (attack * attackComponent + sustain * sustainComponent);
    return std::isfinite (gainDb) ? std::clamp (gainDb, -12.0f, 12.0f) : 0.0f;
}

inline float compressorGainReductionDb (float overThresholdDb, float ratio, float kneeWidthDb) noexcept
{
    const float slope = 1.0f - 1.0f / std::max (1.0f, ratio);
    const float width = std::max (0.0f, kneeWidthDb);
    if (width <= 0.0f)
        return std::max (0.0f, overThresholdDb) * slope;
    const float half = width * 0.5f;
    if (overThresholdDb >= half)
        return overThresholdDb * slope;
    if (overThresholdDb <= -half)
        return 0.0f;
    const float position = overThresholdDb + half;
    return slope * position * position / (2.0f * width);
}

// Linked three-band compressor transfer. Returns a bounded linear gain for one band.
inline float multibandCompressorGain (float detectorLevel, float thresholdDb, float ratio) noexcept
{
    if (! std::isfinite (detectorLevel) || ! std::isfinite (thresholdDb) || ! std::isfinite (ratio)) return 1.0f;
    const float levelDb = detectorLevel > 1.0e-9f ? 20.0f * std::log10 (detectorLevel) : -180.0f;
    const float overDb = levelDb - std::clamp (thresholdDb, -60.0f, 0.0f);
    const float reductionDb = std::clamp (compressorGainReductionDb (overDb, std::clamp (ratio, 1.0f, 20.0f), 6.0f), 0.0f, 48.0f);
    const float gain = std::pow (10.0f, -reductionDb / 20.0f);
    return std::isfinite (gain) ? std::clamp (gain, 0.003981f, 1.0f) : 1.0f;
}

// Sample-peak limiter gain. Caller supplies positive linear peak and ceiling.
inline float limiterGainForPeak (float peak, float ceiling) noexcept
{
    if (!(peak > ceiling) || !(peak > 0.0f) || !(ceiling > 0.0f))
        return 1.0f;
    return ceiling / peak;
}

// Normalised soft-clipping transfer curve used by the Overdrive wet path.
inline float overdriveSample (float input, float driveGain) noexcept
{
    if (! std::isfinite (input) || ! std::isfinite (driveGain)) return 0.0f;
    const float safeDrive = std::max (1.0f, driveGain);
    const float normaliser = std::max (1.0e-6f, std::tanh (safeDrive));
    return std::tanh (std::clamp (input, -64.0f, 64.0f) * safeDrive) / normaliser;
}

// Distortion blends a normalised soft clip with a harder, flat-topped clip.
// shape: 0 = smooth saturation, 1 = hard clipping.
inline float distortionSample (float input, float driveGain, float shape) noexcept
{
    if (! std::isfinite (input) || ! std::isfinite (driveGain) || ! std::isfinite (shape))
        return 0.0f;
    const float drive = std::clamp (driveGain, 1.0f, 64.0f);
    const float x = std::clamp (input, -64.0f, 64.0f) * drive;
    const float softNormaliser = std::max (1.0e-6f, std::tanh (drive));
    const float soft = std::tanh (x) / softNormaliser;
    const float hard = std::clamp (x, -1.0f, 1.0f);
    const float blend = std::clamp (shape, 0.0f, 1.0f);
    return soft + blend * (hard - soft);
}

// Asymmetric, bias-controlled fuzz transfer. Positive and negative half-cycles
// use different drive curves, creating even harmonics without a DC offset.
inline float fuzzSample (float input, float driveGain, float bias) noexcept
{
    if (! std::isfinite (input) || ! std::isfinite (driveGain) || ! std::isfinite (bias))
        return 0.0f;
    const float drive = std::clamp (driveGain, 1.0f, 64.0f);
    const float asymmetry = std::clamp (bias, -1.0f, 1.0f);
    const float positiveDrive = drive * (1.0f + 0.85f * asymmetry);
    const float negativeDrive = drive * (1.0f - 0.85f * asymmetry);
    const float x = std::clamp (input, -64.0f, 64.0f);
    if (x >= 0.0f)
    {
        const float normaliser = std::max (1.0e-6f, std::tanh (positiveDrive));
        return std::tanh (x * positiveDrive) / normaliser;
    }
    const float normaliser = std::max (1.0e-6f, std::tanh (negativeDrive));
    return std::tanh (x * negativeDrive) / normaliser;
}

// Smooth rational saturation: unity small-signal slope, bounded peaks and
// adjustable harmonic density. Unlike tanh clipping, the knee is rational.
inline float saturationSample (float input, float driveGain, float warmth) noexcept
{
    if (! std::isfinite (input) || ! std::isfinite (driveGain) || ! std::isfinite (warmth))
        return 0.0f;
    const float drive = std::clamp (driveGain, 1.0f, 64.0f);
    const float warm = std::clamp (warmth, 0.0f, 1.0f);
    const float knee = 0.25f + 0.75f * warm;
    const float x = std::clamp (input, -64.0f, 64.0f);
    const float magnitude = std::abs (x);
    // Unity small-signal slope with a finite +/-1 asymptote.
    const float shaped = magnitude * (1.0f + drive * knee * magnitude)
        / (1.0f + drive * magnitude + drive * knee * magnitude * magnitude);
    return std::copysign (shaped, x);
}

 
 // High-frequency parallel exciter. Returns only the added harmonic component,
 // leaving the dry signal and its low-frequency body intact.
 inline float harmonicExciterDelta (float highPassed, float driveGain, float warmth) noexcept
 {
     if (! std::isfinite (highPassed) || ! std::isfinite (driveGain) || ! std::isfinite (warmth))
         return 0.0f;
     const float drive = std::clamp (driveGain, 1.0f, 16.0f);
     if (drive <= 1.0001f) return 0.0f;
     const float warm = std::clamp (warmth, 0.0f, 1.0f);
     const float x = std::clamp (highPassed, -8.0f, 8.0f);
     const float shaped = std::tanh (x * drive) / std::max (1.0e-6f, std::tanh (drive));
     const float harmonic = shaped - x;
     return std::isfinite (harmonic) ? harmonic * (0.25f + 0.75f * warm) : 0.0f;
 }

inline float chorusModulationDelayMs (float baseDelayMs, float depthMs, float phase) noexcept
{
    if (! std::isfinite (baseDelayMs) || ! std::isfinite (depthMs) || ! std::isfinite (phase))
        return 12.0f;
    return std::max (1.0f, baseDelayMs + std::max (0.0f, depthMs) * std::sin (phase));
}
inline float linearInterpolate (float a, float b, float fraction) noexcept
{
    if (! std::isfinite (a) || ! std::isfinite (b) || ! std::isfinite (fraction)) return 0.0f;
    const float t = std::clamp (fraction, 0.0f, 1.0f);
    return a + t * (b - a);
}

 
inline float tapeWowFlutterDelayMs (float wowDepthMs, float flutterDepthMs, float wowPhase, float flutterPhase) noexcept
{
    if (! std::isfinite (wowDepthMs) || ! std::isfinite (flutterDepthMs) || ! std::isfinite (wowPhase) || ! std::isfinite (flutterPhase)) return 2.0f;
    const float wow = std::clamp (wowDepthMs, 0.0f, 3.0f) * std::sin (wowPhase);
    const float flutter = std::clamp (flutterDepthMs, 0.0f, 1.0f) * std::sin (flutterPhase);
    return std::clamp (2.0f + wow + flutter, 0.5f, 6.5f);
}

// Rotary-speaker rotor gain: a rotating source combines cyclic amplitude and
// stereo pan modulation. Depth zero is exactly transparent; output stays bounded.
inline float rotarySpeakerGain (float phase, float depth, bool rightChannel) noexcept
{
    if (! std::isfinite (phase) || ! std::isfinite (depth)) return 1.0f;
    const float amount = std::clamp (depth, 0.0f, 1.0f);
    const float channelPhase = phase + (rightChannel ? 1.57079632679f : -1.57079632679f);
    const float pan = std::sin (channelPhase);
    const float amplitude = 0.82f + 0.18f * std::cos (channelPhase);
    const float panGain = 1.0f + 0.35f * amount * pan;
    const float gain = 1.0f + amount * (amplitude * panGain - 1.0f);
    return std::clamp (gain, 0.0f, 1.5f);
}

inline float vibratoDelayMs (float depthMs, float phase) noexcept
{
    if (! std::isfinite (depthMs) || ! std::isfinite (phase)) return 5.0f;
    return std::clamp (5.0f + std::clamp (depthMs, 0.0f, 5.0f) * std::sin (phase), 0.2f, 10.0f);
}

inline float flangerModulationDelayMs (float manualMs, float depthMs, float phase) noexcept
{
    if (! std::isfinite (manualMs) || ! std::isfinite (depthMs) || ! std::isfinite (phase)) return 2.0f;
    return std::clamp (manualMs + std::max (0.0f, depthMs) * std::sin (phase), 0.2f, 15.0f);
}
inline float flangerFeedbackSample (float input, float delayed, float feedback) noexcept
{
    if (! std::isfinite (input) || ! std::isfinite (delayed) || ! std::isfinite (feedback)) return 0.0f;
    const float fb = std::clamp (feedback, -0.95f, 0.95f);
    return std::clamp (input + delayed * fb, -64.0f, 64.0f);
}


// One stable first-order all-pass section; state is owned by the processor.
inline float phaserAllpassSample (float input, float coefficient, float& previousInput, float& previousOutput) noexcept
{
    if (! std::isfinite (input) || ! std::isfinite (coefficient)) { previousInput = previousOutput = 0.0f; return 0.0f; }
    const float a = std::clamp (coefficient, -0.98f, 0.98f);
    const float output = a * input + previousInput - a * previousOutput;
    previousInput = std::clamp (input, -64.0f, 64.0f);
    previousOutput = std::isfinite (output) ? std::clamp (output, -64.0f, 64.0f) : 0.0f;
    return previousOutput;
}

inline float reverbFeedbackForRt60 (float delaySeconds, float decaySeconds, float maximumFeedback) noexcept
{
    if (! std::isfinite (delaySeconds) || ! std::isfinite (decaySeconds) || ! std::isfinite (maximumFeedback))
        return 0.0f;
    const float delay = std::clamp (delaySeconds, 0.0001f, 2.0f);
    const float decay = std::clamp (decaySeconds, 0.1f, 30.0f);
    const float maximum = std::clamp (maximumFeedback, 0.0f, 0.99f);
    return std::clamp (std::pow (10.0f, -3.0f * delay / decay), 0.0f, maximum);
}

inline float delayFeedbackSample (float input, float delayed, float feedback) noexcept
{
    if (! std::isfinite (input) || ! std::isfinite (delayed) || ! std::isfinite (feedback)) return 0.0f;
    return std::clamp (input + delayed * std::clamp (feedback, 0.0f, 0.95f), -64.0f, 64.0f);
}
inline float delayMixSample (float dry, float wet, float mix) noexcept
{
    if (! std::isfinite (dry) || ! std::isfinite (wet) || ! std::isfinite (mix)) return 0.0f;
    const float amount = std::clamp (mix, 0.0f, 1.0f);
    return std::clamp (dry + amount * (wet - dry), -64.0f, 64.0f);
}

// Returns a normalized 0..1 tremolo LFO: sine, triangle, or rounded square.
inline float tremoloLfo (float phaseCycles, float shape) noexcept
{
    if (! std::isfinite (phaseCycles) || ! std::isfinite (shape)) return 0.5f;
    const float p = phaseCycles - std::floor (phaseCycles);
    const float type = std::clamp (std::round (shape), 0.0f, 2.0f);
    if (type < 0.5f) return 0.5f - 0.5f * std::cos (6.28318530718f * p);
    if (type < 1.5f) return 1.0f - std::abs (2.0f * p - 1.0f);
    const float edge = 0.04f;
    if (p < edge) return 0.5f - 0.5f * std::cos (3.14159265359f * p / edge);
    if (p > 1.0f - edge) return 0.5f + 0.5f * std::cos (3.14159265359f * (1.0f - p) / edge);
    return p < 0.5f ? 1.0f : 0.0f;
}

}
