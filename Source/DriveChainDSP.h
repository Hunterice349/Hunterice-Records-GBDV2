#pragma once
#include "EffectChainModel.h"
#include "DSPMath.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>

namespace gbdv::chain
{
static_assert (std::atomic<std::uint32_t>::is_always_lock_free, "32-bit atomics must be lock-free for the audio thread");
static_assert (std::atomic<std::uint8_t>::is_always_lock_free, "8-bit atomics must be lock-free for the audio thread");

class AtomicEffectChainSnapshot
{
public:
    void publish (const EffectChainSnapshot& snapshot) noexcept
    {
        sequence.fetch_add (1u, std::memory_order_acq_rel);
        count.store (snapshot.count, std::memory_order_relaxed);
        for (std::size_t i = 0; i < maxChainNodes; ++i)
        {
            const auto& node = snapshot.nodes[i];
            ids[i].store (node.instanceId, std::memory_order_relaxed);
            types[i].store (static_cast<std::uint8_t> (node.type), std::memory_order_relaxed);
            enabled[i].store (node.enabled ? 1u : 0u, std::memory_order_relaxed);
            parameterCounts[i].store (node.parameterCount, std::memory_order_relaxed);
            for (std::size_t p = 0; p < maxParametersPerNode; ++p)
            {
                std::uint32_t bits = 0;
                static_assert (sizeof (bits) == sizeof (float), "float must be 32-bit");
                const float value = node.normalizedParameters[p];
                std::memcpy (&bits, &value, sizeof (bits));
                values[i][p].store (bits, std::memory_order_relaxed);
            }
        }
        sequence.fetch_add (1u, std::memory_order_release);
    }

    bool tryLoad (EffectChainSnapshot& destination) const noexcept
    {
        const auto before = sequence.load (std::memory_order_acquire);
        if ((before & 1u) != 0u) return false;
        EffectChainSnapshot candidate;
        candidate.count = count.load (std::memory_order_relaxed);
        if (candidate.count > maxChainNodes) return false;
        for (std::size_t i = 0; i < candidate.count; ++i)
        {
            auto& node = candidate.nodes[i];
            node.instanceId = ids[i].load (std::memory_order_relaxed);
            node.type = static_cast<EffectType> (types[i].load (std::memory_order_relaxed));
            node.enabled = enabled[i].load (std::memory_order_relaxed) != 0;
            node.parameterCount = parameterCounts[i].load (std::memory_order_relaxed);
            if (node.parameterCount > maxParametersPerNode) return false;
            for (std::size_t p = 0; p < maxParametersPerNode; ++p)
            {
                const auto bits = values[i][p].load (std::memory_order_relaxed);
                float value = 0.0f;
                std::memcpy (&value, &bits, sizeof (value));
                node.normalizedParameters[p] = value;
            }
        }
        const auto after = sequence.load (std::memory_order_acquire);
        if (before != after || (after & 1u) != 0u) return false;
        destination = candidate;
        return true;
    }

private:
    std::atomic<std::uint32_t> sequence { 0 };
    std::atomic<std::uint8_t> count { 0 };
    std::array<std::atomic<std::uint32_t>, maxChainNodes> ids {};
    std::array<std::atomic<std::uint8_t>, maxChainNodes> types {}, enabled {}, parameterCounts {};
    std::array<std::array<std::atomic<std::uint32_t>, maxParametersPerNode>, maxChainNodes> values {};
};

class EffectChainDSP
{
    static constexpr std::size_t maxModulationDelaySamples = 8192;
    static constexpr std::size_t maxDelayInstances = 8;
    static constexpr std::uint8_t noDelaySlot = 0xffu;
public:
    // Maximum excursion of the delay line, including modulation depth.
    static constexpr float maximumModulationDelayMs (EffectType type) noexcept
    {
        return type == EffectType::Chorus ? 30.0f
            : type == EffectType::Flanger ? 8.0f
            : type == EffectType::Vibrato ? 17.0f : 0.0f;
    }

    void prepare (double rate) noexcept
    {
        sampleRate = std::isfinite (rate) ? std::clamp (rate, 8000.0, 192000.0) : 44100.0;
        smoothing = static_cast<float> (1.0 - std::exp (-1.0 / (sampleRate * 0.02)));
        // Allocate the fixed delay pool during preparation, never in processSample().
        modulationDelayBuffers.reset (new (std::nothrow) float[maxChainNodes * 2 * maxModulationDelaySamples] {});
        // Eight independent one-second stereo delay lines, sized to the active
        // sample rate instead of reserving 192 kHz capacity in every DAW instance.
        delayBufferSamples = static_cast<std::size_t> (sampleRate) + 2;
        delayBuffers.reset (new (std::nothrow) float[maxDelayInstances * 2 * delayBufferSamples] {});
        reset();
    }

    void reset() noexcept
    {
        active = {};
        runtime = {};
        current = {};
        modulationWritePositions = {};
        modulationValidSamples = {};
        if (modulationDelayBuffers)
            std::fill_n (modulationDelayBuffers.get(), maxChainNodes * 2 * maxModulationDelaySamples, 0.0f);
        if (delayBuffers)
            std::fill_n (delayBuffers.get(), maxDelayInstances * 2 * delayBufferSamples, 0.0f);
    }

    void publish (const EffectChainSnapshot& snapshot) noexcept { mailbox.publish (snapshot); }

    void beginBlock() noexcept
    {
        EffectChainSnapshot incoming;
        if (! mailbox.tryLoad (incoming)) return;
        if (incoming.count == current.count)
        {
            bool same = true;
            for (std::size_t i = 0; i < incoming.count; ++i)
                same = same && incoming.nodes[i].instanceId == current.nodes[i].instanceId;
            if (same)
            {
                current = incoming;
                for (std::size_t i = 0; i < current.count; ++i)
                    updateTargets (current.nodes[i], runtime[i]);
                return;
            }
        }

        const auto previous = runtime;
        const auto previousActive = active;
        // Topology/order changes reset modulation buffers so delay history can
        // never be attached to a different effect instance after reordering.
        runtime = {};
        active = {};
        modulationWritePositions = {};
        modulationValidSamples = {};
        std::array<bool, maxChainNodes> newlyCreated {};
        for (std::size_t i = 0; i < incoming.count; ++i)
        {
            const auto id = incoming.nodes[i].instanceId;
            for (std::size_t old = 0; old < maxChainNodes; ++old)
                if (previousActive[old] && previous[old].instanceId == id)
                {
                    runtime[i] = previous[old];
                    active[i] = true;
                    break;
                }
            if (! active[i])
            {
                runtime[i].instanceId = id;
                runtime[i].driveGain = 1.0f;
                runtime[i].toneCoefficient = 0.5f;
                runtime[i].mix = 0.0f;
                runtime[i].level = 1.0f;
                runtime[i].shape = 0.5f;
                runtime[i].bias = 0.5f;
                runtime[i].warmth = 0.5f;
                active[i] = true;
                newlyCreated[i] = true;
            }
        }
        current = incoming;
        std::array<bool, maxDelayInstances> usedDelaySlots {};
        for (std::size_t i = 0; i < current.count; ++i)
        {
            if (current.nodes[i].type != EffectType::Delay) continue;
            auto& delayState = runtime[i];
            if (delayState.delaySlot < maxDelayInstances && ! usedDelaySlots[delayState.delaySlot])
            {
                usedDelaySlots[delayState.delaySlot] = true;
                continue;
            }
            delayState.delaySlot = noDelaySlot;
            for (std::size_t slot = 0; slot < maxDelayInstances; ++slot)
                if (! usedDelaySlots[slot])
                {
                    delayState.delaySlot = static_cast<std::uint8_t> (slot);
                    usedDelaySlots[slot] = true;
                    if (delayBuffers)
                        std::fill_n (delayBuffers.get() + slot * 2 * delayBufferSamples, 2 * delayBufferSamples, 0.0f);
                    delayState.delayWritePosition = 0;
                    delayState.delayToneState = {};
                    break;
                }
        }
        for (std::size_t i = 0; i < current.count; ++i)
        {
            updateTargets (current.nodes[i], runtime[i]);
            // New nodes start at their saved parameter values. Smoothing is
            // reserved for subsequent automation, not an unintended startup ramp.
            if (newlyCreated[i] && current.nodes[i].type == EffectType::RingModulator)
            {
                runtime[i].rate = runtime[i].targetRate;
                runtime[i].ringStereo = runtime[i].targetRingStereo;
                runtime[i].modMix = runtime[i].targetModMix;
            }
            if (newlyCreated[i] && current.nodes[i].type == EffectType::Bitcrusher)
            {
                runtime[i].crushMix = runtime[i].targetCrushMix;
                runtime[i].crushLevel = runtime[i].targetCrushLevel;
                runtime[i].crushCounter = 0;
            }
            if (newlyCreated[i] && current.nodes[i].type == EffectType::StereoWidener)
                runtime[i].stereoWidth = runtime[i].targetStereoWidth;
            if (newlyCreated[i] && current.nodes[i].type == EffectType::BassMono)
            {
                runtime[i].bassMonoCoefficient = runtime[i].targetBassMonoCoefficient;
                runtime[i].bassMonoAmount = runtime[i].targetBassMonoAmount;
            }
            if (newlyCreated[i] && current.nodes[i].type == EffectType::AutoPan)
            {
                runtime[i].rate = runtime[i].targetRate;
                runtime[i].depth = runtime[i].targetDepth;
                runtime[i].autoPanStereo = runtime[i].targetAutoPanStereo;
                runtime[i].modMix = runtime[i].targetModMix;
            }
            if (newlyCreated[i] && current.nodes[i].type == EffectType::Delay)
            {
                runtime[i].delayTimeSamples = runtime[i].targetDelayTimeSamples;
                runtime[i].delayFeedback = runtime[i].targetDelayFeedback;
                runtime[i].delayToneCoefficient = runtime[i].targetDelayToneCoefficient;
                runtime[i].delayMix = runtime[i].targetDelayMix;
            }
        }
    }

    void processSample (float& left, float& right, int channels, std::uint32_t legacyEnabledMask = 0u) noexcept
    {
        const int channelCount = channels > 1 ? 2 : 1;
        for (std::size_t i = 0; i < current.count; ++i)
        {
            const auto& node = current.nodes[i];
            if (! node.enabled || node.instanceId == 0) continue;
            const auto typeBit = static_cast<unsigned> (node.type);
            if (typeBit < 32u && (legacyEnabledMask & (std::uint32_t { 1 } << typeBit)) != 0u)
                continue; // The matching legacy APVTS effect already processed this sample.
            const auto required = requiredParameters (node.type);
            if (required == 0 || node.parameterCount < required) continue;

            auto& state = runtime[i];
            if (node.type == EffectType::Delay)
            {
                if (! delayBuffers || state.delaySlot >= maxDelayInstances) continue;
                state.delayTimeSamples += smoothing * (state.targetDelayTimeSamples - state.delayTimeSamples);
                state.delayFeedback += smoothing * (state.targetDelayFeedback - state.delayFeedback);
                state.delayToneCoefficient += smoothing * (state.targetDelayToneCoefficient - state.delayToneCoefficient);
                state.delayMix += smoothing * (state.targetDelayMix - state.delayMix);
                const auto base = static_cast<std::size_t> (state.delaySlot) * 2 * delayBufferSamples;
                const auto delaySamples = std::clamp (state.delayTimeSamples, 0.001f * static_cast<float> (sampleRate),
                    static_cast<float> (std::min (delayBufferSamples - 2,
                        static_cast<std::size_t> (sampleRate) - 2)));
                const auto whole = static_cast<std::size_t> (delaySamples);
                const float fraction = delaySamples - static_cast<float> (whole);
                const auto readA = (state.delayWritePosition + delayBufferSamples - whole) % delayBufferSamples;
                const auto readB = (readA + delayBufferSamples - 1) % delayBufferSamples;
                const float dryL = std::isfinite (left) ? std::clamp (left, -64.0f, 64.0f) : 0.0f;
                const float dryR = channelCount > 1 && std::isfinite (right)
                    ? std::clamp (right, -64.0f, 64.0f) : 0.0f;
                float wetL = delayBuffers[base + readA] + fraction
                    * (delayBuffers[base + readB] - delayBuffers[base + readA]);
                float wetR = delayBuffers[base + delayBufferSamples + readA] + fraction
                    * (delayBuffers[base + delayBufferSamples + readB] - delayBuffers[base + delayBufferSamples + readA]);
                state.delayToneState[0] += state.delayToneCoefficient * (wetL - state.delayToneState[0]);
                state.delayToneState[1] += state.delayToneCoefficient * (wetR - state.delayToneState[1]);
                wetL = state.delayToneState[0];
                wetR = state.delayToneState[1];
                delayBuffers[base + state.delayWritePosition] = std::clamp (dryL + wetL * state.delayFeedback, -64.0f, 64.0f);
                if (channelCount > 1)
                    delayBuffers[base + delayBufferSamples + state.delayWritePosition] =
                        std::clamp (dryR + wetR * state.delayFeedback, -64.0f, 64.0f);
                else
                    delayBuffers[base + delayBufferSamples + state.delayWritePosition] = 0.0f;
                if (++state.delayWritePosition >= delayBufferSamples) state.delayWritePosition = 0;
                left = dryL + state.delayMix * (wetL - dryL);
                if (channelCount > 1) right = dryR + state.delayMix * (wetR - dryR);
                if (! std::isfinite (left)) left = 0.0f;
                if (! std::isfinite (right)) right = 0.0f;
                continue;
            }
            if (node.type == EffectType::RingModulator)
            {
                state.rate += smoothing * (state.targetRate - state.rate);
                state.modMix += smoothing * (state.targetModMix - state.modMix);
                state.ringStereo += smoothing * (state.targetRingStereo - state.ringStereo);
                const float carrierL = static_cast<float> (std::sin (state.phase));
                const float carrierR = static_cast<float> (std::sin (state.phase + state.ringStereo * 3.14159265359f));
                const float wetL = dsp::ringModulatorSample (left, carrierL);
                const float wetR = dsp::ringModulatorSample (right, carrierR);
                left += state.modMix * (wetL - left);
                if (channelCount > 1) right += state.modMix * (wetR - right);
                state.phase += 6.28318530718 * static_cast<double> (state.rate) / sampleRate;
                if (state.phase >= 6.28318530718) state.phase -= 6.28318530718;
                if (! std::isfinite (left)) left = 0.0f;
                if (! std::isfinite (right)) right = 0.0f;
                continue;
            }
            if (node.type == EffectType::Bitcrusher)
            {
                state.crushMix += smoothing * (state.targetCrushMix - state.crushMix);
                state.crushLevel += smoothing * (state.targetCrushLevel - state.crushLevel);
                if (state.crushCounter <= 0)
                {
                    state.crushHeld[0] = dsp::bitcrusherQuantize (left, state.crushBitDepth);
                    state.crushHeld[1] = dsp::bitcrusherQuantize (right, state.crushBitDepth);
                }
                left += state.crushMix * (state.crushHeld[0] * state.crushLevel - left);
                if (channelCount > 1)
                    right += state.crushMix * (state.crushHeld[1] * state.crushLevel - right);
                if (++state.crushCounter >= state.crushPeriod) state.crushCounter = 0;
                if (! std::isfinite (left)) left = 0.0f;
                if (! std::isfinite (right)) right = 0.0f;
                continue;
            }
            if (node.type == EffectType::StereoWidener)
            {
                state.stereoWidth += smoothing * (state.targetStereoWidth - state.stereoWidth);
                if (channelCount > 1)
                {
                    const auto widened = dsp::stereoWidenerSample (left, right, state.stereoWidth);
                    left = widened.left;
                    right = widened.right;
                }
                continue;
            }
            if (node.type == EffectType::BassMono)
            {
                state.bassMonoCoefficient += smoothing * (state.targetBassMonoCoefficient - state.bassMonoCoefficient);
                state.bassMonoAmount += smoothing * (state.targetBassMonoAmount - state.bassMonoAmount);
                if (channelCount > 1)
                {
                    // Process the M/S side signal directly. Cascaded complementary
                    // one-pole high-pass stages avoid phase cancellation from subtracting
                    // a two-pole low-pass signal from the dry channels.
                    const float mid = 0.5f * (left + right);
                    const float side = 0.5f * (left - right);
                    const float lowStage1 = dsp::onePoleLowpassSample (side, state.bassMonoCoefficient, state.bassMonoSideLowState[0]);
                    const float highStage1 = side - lowStage1;
                    const float lowStage2 = dsp::onePoleLowpassSample (highStage1, state.bassMonoCoefficient, state.bassMonoSideLowState[1]);
                    const float highSide = highStage1 - lowStage2;
                    const float amount = std::clamp (state.bassMonoAmount * 0.01f, 0.0f, 1.0f);
                    const float outputSide = side + amount * (highSide - side);
                    left = mid + outputSide;
                    right = mid - outputSide;
                }
                continue;
            }
            if (node.type == EffectType::AutoPan)
            {
                state.rate += smoothing * (state.targetRate - state.rate);
                state.depth += smoothing * (state.targetDepth - state.depth);
                state.modMix += smoothing * (state.targetModMix - state.modMix);
                state.autoPanStereo += smoothing * (state.targetAutoPanStereo - state.autoPanStereo);
                if (channelCount > 1)
                {
                    const float pan = std::clamp (std::sin (static_cast<float> (state.phase))
                                                  * state.depth * state.autoPanStereo, -1.0f, 1.0f);
                    const float gainL = std::sqrt (0.5f * (1.0f - pan));
                    const float gainR = std::sqrt (0.5f * (1.0f + pan));
                    const float wetL = left * gainL * 1.41421356f;
                    const float wetR = right * gainR * 1.41421356f;
                    left += state.modMix * (wetL - left);
                    right += state.modMix * (wetR - right);
                }
                state.phase += 6.28318530718 * static_cast<double> (state.rate) / sampleRate;
                if (state.phase >= 6.28318530718) state.phase -= 6.28318530718;
                if (! std::isfinite (left)) left = 0.0f;
                if (! std::isfinite (right)) right = 0.0f;
                continue;
            }
            if (node.type == EffectType::ParametricEQ)
            {
                const float dryL = left, dryR = right;
                const float wetL = dsp::processBiquad (left, state.eqCoefficients, state.eqStates[0]);
                left = dryL + state.eqMix * (wetL - dryL);
                if (channelCount > 1)
                {
                    const float wetR = dsp::processBiquad (right, state.eqCoefficients, state.eqStates[1]);
                    right = dryR + state.eqMix * (wetR - dryR);
                }
                if (! std::isfinite (left)) left = 0.0f;
                if (! std::isfinite (right)) right = 0.0f;
                continue;
            }
            if (isDynamics (node.type))
            {
                processDynamicsSample (left, right, channelCount, state, node.type);
                continue;
            }
            if (isModulator (node.type))
            {
                state.rate += smoothing * (state.targetRate - state.rate);
                state.depth += smoothing * (state.targetDepth - state.depth);
                state.modMix += smoothing * (state.targetModMix - state.modMix);
                state.feedback += smoothing * (state.targetFeedback - state.feedback);
                state.baseDelayMs += smoothing * (state.targetBaseDelayMs - state.baseDelayMs);
                left = processModulatorChannel (left, state, node.type, i, 0u, 0.0f);
                if (channelCount > 1)
                    right = processModulatorChannel (right, state, node.type, i, 1u, 1.57079632679f);
                if (++modulationWritePositions[i] >= maxModulationDelaySamples)
                    modulationWritePositions[i] = 0;
                modulationValidSamples[i] = std::min (modulationValidSamples[i] + 1, maxModulationDelaySamples);
                state.phase += 6.28318530718 * static_cast<double> (state.rate) / sampleRate;
                if (state.phase >= 6.28318530718) state.phase -= 6.28318530718;
                if (! std::isfinite (left)) left = 0.0f;
                if (! std::isfinite (right)) right = 0.0f;
                continue;
            }
            state.driveGain += smoothing * (state.targetDriveGain - state.driveGain);
            state.toneCoefficient += smoothing * (state.targetToneCoefficient - state.toneCoefficient);
            state.mix += smoothing * (state.targetMix - state.mix);
            state.level += smoothing * (state.targetLevel - state.level);
            state.shape += smoothing * (state.targetShape - state.shape);
            state.bias += smoothing * (state.targetBias - state.bias);
            state.warmth += smoothing * (state.targetWarmth - state.warmth);

            left = processChannel (left, state, node.type);
            if (channelCount > 1) right = processChannel (right, state, node.type, true);
            if (! std::isfinite (left)) left = 0.0f;
            if (! std::isfinite (right)) right = 0.0f;
        }
    }

private:
    struct Runtime
    {
        std::uint32_t instanceId = 0;
        std::uint8_t delaySlot = noDelaySlot;
        std::size_t delayWritePosition = 0;
        std::array<float, 2> delayToneState {};
        float delayTimeSamples = 4800.0f, targetDelayTimeSamples = 4800.0f;
        float delayFeedback = 0.35f, targetDelayFeedback = 0.35f;
        float delayToneCoefficient = 0.25f, targetDelayToneCoefficient = 0.25f;
        float delayMix = 0.35f, targetDelayMix = 0.35f;
        float driveGain = 1.0f, toneCoefficient = 0.5f, mix = 0.0f, level = 1.0f;
        float shape = 0.5f, bias = 0.5f, warmth = 0.5f;
        float targetDriveGain = 1.0f, targetToneCoefficient = 0.5f, targetMix = 0.0f, targetLevel = 1.0f;
        float targetShape = 0.5f, targetBias = 0.5f, targetWarmth = 0.5f;
        std::array<float, 2> toneState {};
        float rate = 1.0f, depth = 0.0f, modMix = 1.0f, feedback = 0.0f;
        float targetRate = 1.0f, targetDepth = 0.0f, targetModMix = 1.0f, targetFeedback = 0.0f;
        float baseDelayMs = 12.0f, targetBaseDelayMs = 12.0f;
        float ringStereo = 0.0f, targetRingStereo = 0.0f;
        float crushBitDepth = 16.0f, crushMix = 1.0f, crushLevel = 1.0f;
        float targetCrushMix = 1.0f, targetCrushLevel = 1.0f;
        int crushPeriod = 1, crushCounter = 0;
        std::array<float, 2> crushHeld {};
        float detectorEnvelope = 0.0f, attackCoefficient = 0.01f, releaseCoefficient = 0.001f;
        dsp::BiquadCoefficients eqCoefficients {};
        std::array<dsp::BiquadState, 2> eqStates {};
        float eqMix = 1.0f;
        float thresholdDb = -18.0f, ratio = 3.0f, makeupGain = 1.0f, limiterCeiling = 0.8912509f;
        float expanderRangeDb = 24.0f;
        float stereoWidth = 100.0f, targetStereoWidth = 100.0f;
        float autoPanStereo = 1.0f, targetAutoPanStereo = 1.0f;
        float bassMonoCoefficient = 0.0f, targetBassMonoCoefficient = 0.0f;
        float bassMonoAmount = 0.0f, targetBassMonoAmount = 0.0f;
        std::array<float, 2> bassMonoSideLowState {}; // cascaded M/S side low-pass states
        double phase = 0.0;
        std::array<std::array<float, 4>, 2> allpassInput {}, allpassOutput {};
    };

    void updateTargets (const EffectNode& node, Runtime& state) const noexcept
    {
        if (node.type == EffectType::Delay)
        {
            state.targetDelayTimeSamples = parameter (node, 0, 1.0f, 1000.0f) * 0.001f * static_cast<float> (sampleRate);
            state.targetDelayFeedback = parameter (node, 1, 0.0f, 0.92f);
            const float cutoffHz = std::min (parameter (node, 2, 800.0f, 16000.0f), 0.45f * static_cast<float> (sampleRate));
            state.targetDelayToneCoefficient = 1.0f - std::exp (-6.28318530718f * cutoffHz / static_cast<float> (sampleRate));
            state.targetDelayMix = parameter (node, 3, 0.0f, 1.0f);
            return;
        }
        if (node.type == EffectType::RingModulator)
        {
            state.targetRate = parameter (node, 0, 20.0f, 2000.0f);
            state.targetRingStereo = parameter (node, 1, 0.0f, 1.0f);
            state.targetModMix = parameter (node, 2, 0.0f, 1.0f);
            return;
        }
        if (node.type == EffectType::Bitcrusher)
        {
            state.crushBitDepth = parameter (node, 0, 4.0f, 16.0f);
            state.crushPeriod = static_cast<int> (std::lround (parameter (node, 1, 1.0f, 32.0f)));
            state.crushPeriod = std::clamp (state.crushPeriod, 1, 32);
            state.targetCrushMix = parameter (node, 2, 0.0f, 1.0f);
            state.targetCrushLevel = std::pow (10.0f, parameter (node, 3, -12.0f, 12.0f) / 20.0f);
            state.crushCounter = 0;
            return;
        }
        if (node.type == EffectType::StereoWidener)
        {
            state.targetStereoWidth = parameter (node, 0, 0.0f, 200.0f);
            return;
        }
        if (node.type == EffectType::BassMono)
        {
            const float cutoffHz = parameter (node, 0, 60.0f, 250.0f);
            state.targetBassMonoCoefficient = dsp::onePoleLowpassCoefficient (cutoffHz, static_cast<float> (sampleRate));
            state.targetBassMonoAmount = parameter (node, 1, 0.0f, 100.0f);
            return;
        }
        if (node.type == EffectType::AutoPan)
        {
            state.targetRate = parameter (node, 0, 0.05f, 10.0f);
            state.targetDepth = parameter (node, 1, 0.0f, 1.0f);
            state.targetAutoPanStereo = parameter (node, 2, 0.0f, 1.0f);
            state.targetModMix = parameter (node, 3, 0.0f, 1.0f);
            return;
        }
        if (node.type == EffectType::ParametricEQ)
        {
            const float frequency = 20.0f * std::pow (900.0f, parameter (node, 0, 0.0f, 1.0f));
            const float q = parameter (node, 1, 0.2f, 10.0f);
            const float gainDb = parameter (node, 2, -18.0f, 18.0f);
            state.eqCoefficients = dsp::makePeakingEq (static_cast<float> (sampleRate), frequency, q, gainDb);
            state.eqMix = parameter (node, 3, 0.0f, 1.0f);
            return;
        }
        if (isDynamics (node.type))
        {
            state.thresholdDb = node.type == EffectType::Limiter ? -12.0f + parameter (node, 0, 0.0f, 12.0f) : parameter (node, 0, -60.0f, 0.0f);
            state.ratio = node.type == EffectType::Limiter ? 20.0f : parameter (node, 1, 1.0f, 20.0f);
            state.expanderRangeDb = node.type == EffectType::Expander ? parameter (node, 2, 0.0f, 48.0f) : 24.0f;
            const float attackMs = node.type == EffectType::Limiter ? 0.1f : parameter (node, node.type == EffectType::Expander ? 3u : 2u, 0.1f, 100.0f);
            const float releaseMs = node.type == EffectType::Limiter ? parameter (node, 1, 10.0f, 500.0f) : parameter (node, node.type == EffectType::Expander ? 4u : 3u, 10.0f, 1000.0f);
            state.attackCoefficient = 1.0f - std::exp (-1.0f / static_cast<float> (sampleRate * attackMs * 0.001f));
            state.releaseCoefficient = 1.0f - std::exp (-1.0f / static_cast<float> (sampleRate * releaseMs * 0.001f));
            state.makeupGain = node.type == EffectType::Limiter || node.type == EffectType::Expander ? 1.0f : std::pow (10.0f, parameter (node, 4, -12.0f, 24.0f) / 20.0f);
            state.limiterCeiling = std::pow (10.0f, state.thresholdDb / 20.0f);
            return;
        }
        if (isModulator (node.type))
        {
            state.targetRate = node.type == EffectType::Phaser ? parameter (node, 0, 0.05f, 8.0f)
                : node.type == EffectType::Tremolo ? parameter (node, 0, 0.1f, 12.0f)
                : node.type == EffectType::Flanger ? parameter (node, 0, 0.05f, 5.0f)
                : node.type == EffectType::Vibrato ? parameter (node, 0, 0.1f, 8.0f)
                : parameter (node, 0, 0.1f, 5.0f);
            state.targetDepth = parameter (node, 1, 0.0f, 1.0f);
            state.targetFeedback = (node.type == EffectType::Flanger || node.type == EffectType::Phaser)
                ? parameter (node, 2, -0.85f, 0.85f) : 0.0f;
            state.targetModMix = parameter (node, 3, 0.0f, 1.0f);
            state.targetBaseDelayMs = node.type == EffectType::Flanger ? parameter (node, 4, 0.5f, 5.0f)
                : node.type == EffectType::Vibrato ? parameter (node, 4, 3.0f, 12.0f)
                : node.type == EffectType::Chorus ? parameter (node, 4, 8.0f, 24.0f) : 12.0f;
            return;
        }
        const float maximumDriveDb = (node.type == EffectType::Distortion || node.type == EffectType::Fuzz) ? 36.0f : 30.0f;
        const float driveDb = parameter (node, 0, 0.0f, maximumDriveDb);
        state.targetDriveGain = std::pow (10.0f, driveDb / 20.0f);
        const std::size_t toneIndex = node.type == EffectType::Overdrive ? 1u
            : node.type == EffectType::Distortion ? 2u : node.type == EffectType::Fuzz ? 2u : 0u;
        const std::size_t mixIndex = node.type == EffectType::Overdrive ? 2u
            : node.type == EffectType::Distortion ? 3u : node.type == EffectType::Fuzz ? 3u : 2u;
        const std::size_t levelIndex = node.type == EffectType::Overdrive ? 3u
            : node.type == EffectType::Distortion ? 4u : node.type == EffectType::Fuzz ? 4u : 3u;
        const float toneHz = node.type == EffectType::Saturation ? 12000.0f
            : parameter (node, toneIndex, 500.0f, 16000.0f);
        state.targetToneCoefficient = std::exp (-6.28318530718f * toneHz / static_cast<float> (sampleRate));
        state.targetMix = parameter (node, mixIndex, 0.0f, 1.0f);
        state.targetLevel = std::pow (10.0f, parameter (node, levelIndex, -24.0f, 12.0f) / 20.0f);
        state.targetShape = node.type == EffectType::Distortion ? parameter (node, 1, 0.0f, 1.0f) : 0.5f;
        state.targetBias = node.type == EffectType::Fuzz ? parameter (node, 1, -1.0f, 1.0f) : 0.0f;
        state.targetWarmth = node.type == EffectType::Saturation ? parameter (node, 1, 0.0f, 1.0f) : 0.5f;
    }

    static std::uint8_t requiredParameters (EffectType type) noexcept
    {
        switch (type)
        {
            case EffectType::Overdrive: return 4;
            case EffectType::Distortion: return 5;
            case EffectType::Fuzz: return 5;
            case EffectType::Saturation: return 4;
            case EffectType::Tremolo: return 4;
            case EffectType::Phaser: return 4;
            case EffectType::Chorus: return 5;
            case EffectType::Flanger: return 5;
            case EffectType::Vibrato: return 5;
            case EffectType::Compressor: return 5;
            case EffectType::Limiter: return 2;
            case EffectType::Expander: return 5;
            case EffectType::ParametricEQ: return 4;
            case EffectType::RingModulator: return 3;
            case EffectType::Bitcrusher: return 4;
            case EffectType::StereoWidener: return 1;
            case EffectType::BassMono: return 2;
            case EffectType::AutoPan: return 4;
            case EffectType::Delay: return 4;
            default: return 0;
        }
    }

    static float parameter (const EffectNode& node, std::size_t index, float minimum, float maximum) noexcept
    {
        const float value = node.normalizedParameters[index];
        const float normalized = std::isfinite (value) ? std::clamp (value, 0.0f, 1.0f) : 0.5f;
        return minimum + normalized * (maximum - minimum);
    }

    static bool isDynamics (EffectType type) noexcept
    {
        return type == EffectType::Compressor || type == EffectType::Limiter || type == EffectType::Expander;
    }

    static bool isModulator (EffectType type) noexcept
    {
        return type == EffectType::Tremolo || type == EffectType::Phaser
            || type == EffectType::Chorus || type == EffectType::Flanger
            || type == EffectType::Vibrato;
    }

    void processDynamicsSample (float& left, float& right, int channelCount,
                                Runtime& state, EffectType type) noexcept
    {
        const float dryLeft = std::isfinite (left) ? std::clamp (left, -64.0f, 64.0f) : 0.0f;
        const float dryRight = channelCount > 1 && std::isfinite (right)
            ? std::clamp (right, -64.0f, 64.0f) : 0.0f;

        // A single peak detector drives both channels. This keeps compressor,
        // expander and limiter gain identical across stereo, preventing image shift.
        const float linkedPeak = std::max (std::abs (dryLeft), std::abs (dryRight));
        const float coefficient = linkedPeak > state.detectorEnvelope
            ? state.attackCoefficient : state.releaseCoefficient;
        state.detectorEnvelope += coefficient * (linkedPeak - state.detectorEnvelope);
        state.detectorEnvelope = std::isfinite (state.detectorEnvelope)
            ? std::clamp (state.detectorEnvelope, 0.0f, 64.0f) : 0.0f;

        const float levelDb = state.detectorEnvelope > 1.0e-9f
            ? 20.0f * std::log10 (state.detectorEnvelope) : -180.0f;
        float gain = state.makeupGain;
        if (type == EffectType::Limiter)
        {
            if (state.detectorEnvelope > state.limiterCeiling)
                gain *= state.limiterCeiling / state.detectorEnvelope;
        }
        else if (type == EffectType::Expander)
        {
            const float gainDb = dsp::expanderGainDb (levelDb, state.thresholdDb, state.ratio, state.expanderRangeDb);
            gain *= std::pow (10.0f, std::clamp (gainDb, -60.0f, 0.0f) / 20.0f);
        }
        else
        {
            const float reductionDb = dsp::compressorGainReductionDb (levelDb - state.thresholdDb, state.ratio, 6.0f);
            gain *= std::pow (10.0f, -std::clamp (reductionDb, 0.0f, 60.0f) / 20.0f);
        }

        const float outputLeft = dryLeft * gain;
        left = std::isfinite (outputLeft) ? std::clamp (outputLeft, -64.0f, 64.0f) : 0.0f;
        if (channelCount > 1)
        {
            const float outputRight = dryRight * gain;
            right = std::isfinite (outputRight) ? std::clamp (outputRight, -64.0f, 64.0f) : 0.0f;
        }
    }

    float processModulatorChannel (float input, Runtime& state, EffectType type,
                                   std::size_t nodeIndex, std::size_t channel, float phaseOffset) noexcept
    {
        const float dry = std::isfinite (input) ? std::clamp (input, -64.0f, 64.0f) : 0.0f;
        const float phase = static_cast<float> (state.phase) + phaseOffset;
        if (type == EffectType::Tremolo)
        {
            const float lfo = 0.5f + 0.5f * std::sin (phase);
            const float gain = 1.0f - state.depth * lfo;
            const float wet = dry * gain;
            const float output = dry + state.modMix * (wet - dry);
            return std::isfinite (output) ? std::clamp (output, -64.0f, 64.0f) : 0.0f;
        }

        if (type == EffectType::Chorus || type == EffectType::Flanger || type == EffectType::Vibrato)
        {
            const float lfo = std::sin (phase);
            const float maxDepthMs = type == EffectType::Flanger ? 3.0f : type == EffectType::Vibrato ? 5.0f : 6.0f;
            const float delayMs = std::clamp (state.baseDelayMs + lfo * state.depth * maxDepthMs,
                                              type == EffectType::Flanger ? 0.5f : 1.0f,
                                              maximumModulationDelayMs (type));
            const float delaySamples = std::clamp (delayMs * 0.001f * static_cast<float> (sampleRate),
                                                    1.0f, static_cast<float> (maxModulationDelaySamples - 3));
            const int whole = static_cast<int> (delaySamples);
            const float fraction = delaySamples - static_cast<float> (whole);
            const int size = static_cast<int> (maxModulationDelaySamples);
            int readA = static_cast<int> (modulationWritePositions[nodeIndex]) - whole;
            while (readA < 0) readA += size;
            const int readB = (readA - 1 + size) % size;
            if (! modulationDelayBuffers) return dry;
            const auto bufferOffset = (nodeIndex * 2u + channel) * maxModulationDelaySamples;
            float* const line = modulationDelayBuffers.get() + bufferOffset;
            const float delayed = whole <= static_cast<int> (modulationValidSamples[nodeIndex])
                ? dsp::linearInterpolate (line[static_cast<std::size_t> (readA)],
                                          line[static_cast<std::size_t> (readB)], fraction)
                : 0.0f;
            const float feedbackInput = type == EffectType::Flanger
                ? dry + delayed * state.feedback : dry;
            line[modulationWritePositions[nodeIndex]] = std::clamp (
                std::isfinite (feedbackInput) ? feedbackInput : 0.0f, -64.0f, 64.0f);
            const float wet = delayed;
            const float output = dry + state.modMix * (wet - dry);
            return std::isfinite (output) ? std::clamp (output, -64.0f, 64.0f) : 0.0f;
        }

        const float sweep = 350.0f + 2650.0f * (0.5f + 0.5f * std::sin (phase)) * state.depth;
        const float tangent = std::tan (3.14159265359f * std::clamp (sweep, 80.0f, 5000.0f)
                                        / static_cast<float> (sampleRate));
        const float coefficient = std::clamp ((tangent - 1.0f) / (tangent + 1.0f), -0.95f, 0.95f);
        float stage = dry + state.feedback * state.allpassOutput[channel][3];
        for (std::size_t s = 0; s < 4; ++s)
            stage = dsp::phaserAllpassSample (stage, coefficient,
                state.allpassInput[channel][s], state.allpassOutput[channel][s]);
        const float wet = stage;
        const float output = dry + state.modMix * (wet - dry);
        return std::isfinite (output) ? std::clamp (output, -64.0f, 64.0f) : 0.0f;
    }

    float processChannel (float input, Runtime& state, EffectType type, bool right = false) noexcept
    {
        const auto channel = right ? 1u : 0u;
        const float dry = std::isfinite (input) ? std::clamp (input, -64.0f, 64.0f) : 0.0f;
        float shaped = dry;
        switch (type)
        {
            case EffectType::Overdrive: shaped = dsp::overdriveSample (dry, state.driveGain); break;
            case EffectType::Distortion: shaped = dsp::distortionSample (dry, state.driveGain, state.shape); break;
            case EffectType::Fuzz: shaped = dsp::fuzzSample (dry, state.driveGain, state.bias); break;
            case EffectType::Saturation: shaped = dsp::saturationSample (dry, state.driveGain, state.warmth); break;
            default: return dry;
        }
        state.toneState[channel] += state.toneCoefficient * (shaped - state.toneState[channel]);
        const float output = dry + state.mix * (state.toneState[channel] * state.level - dry);
        return std::isfinite (output) ? std::clamp (output, -64.0f, 64.0f) : 0.0f;
    }

    AtomicEffectChainSnapshot mailbox;
    EffectChainSnapshot current {};
    std::array<Runtime, maxChainNodes> runtime {};
    std::array<bool, maxChainNodes> active {};
    std::unique_ptr<float[]> modulationDelayBuffers;
    std::unique_ptr<float[]> delayBuffers;
    std::size_t delayBufferSamples = 48002;
    std::array<std::size_t, maxChainNodes> modulationWritePositions {};
    std::array<std::size_t, maxChainNodes> modulationValidSamples {};
    double sampleRate = 44100.0;
    float smoothing = 0.01f;
};

using DriveChainDSP = EffectChainDSP;
} // namespace gbdv::chain
