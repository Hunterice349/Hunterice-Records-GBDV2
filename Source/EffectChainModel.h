#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace gbdv::chain
{
enum class EffectType : std::uint8_t
{
    Overdrive = 1, Distortion, Fuzz, Saturation, Chorus, Flanger, Phaser, Tremolo,
    Vibrato, TapeWowFlutter, Delay, RoomReverb, PlateReverb, HallReverb,
    Compressor, ThreeBandCompressor, Limiter, AutoFilter, AutoWah, AutoPan,
    RingModulator, Bitcrusher, DeEsser, BassMono, RotarySpeaker, HarmonicExciter,
    StereoWidener, ParametricEQ, Expander
};

constexpr std::size_t maxChainNodes = 24;
constexpr std::size_t maxParametersPerNode = 12;
constexpr std::uint32_t maxInstanceId = 0x7fffffffu;
constexpr std::uint32_t chainStateVersion = 1;

struct EffectNode
{
    std::uint32_t instanceId = 0;
    EffectType type = EffectType::Overdrive;
    bool enabled = true;
    std::uint8_t parameterCount = 0;
    std::array<float, maxParametersPerNode> normalizedParameters {};
};

struct EffectChainSnapshot
{
    std::uint32_t version = chainStateVersion;
    std::uint32_t nextInstanceId = 1;
    std::uint8_t count = 0;
    std::array<EffectNode, maxChainNodes> nodes {};
};

class EffectChainModel
{
public:
    using Snapshot = EffectChainSnapshot;
    using Node = EffectNode;

    void clear() noexcept { state = {}; }
    std::size_t size() const noexcept { return state.count; }
    bool empty() const noexcept { return state.count == 0; }

    const Node* get (std::size_t index) const noexcept
    {
        return index < state.count ? &state.nodes[index] : nullptr;
    }
    const Node* find (std::uint32_t id) const noexcept
    {
        for (std::size_t i = 0; i < state.count; ++i)
            if (state.nodes[i].instanceId == id) return &state.nodes[i];
        return nullptr;
    }

    std::uint32_t add (EffectType type, std::uint8_t parameterCount, bool enabled = true) noexcept
    {
        if (! isValidType (type) || parameterCount > maxParametersPerNode || state.count >= maxChainNodes)
            return 0;
        const auto id = allocateId();
        if (id == 0) return 0;
        Node node;
        node.instanceId = id;
        node.type = type;
        node.enabled = enabled;
        node.parameterCount = parameterCount;
        node.normalizedParameters.fill (0.5f);
        state.nodes[state.count++] = node;
        return id;
    }

    bool remove (std::uint32_t id) noexcept
    {
        const auto index = indexOf (id);
        if (index >= state.count) return false;
        for (std::size_t i = index; i + 1 < state.count; ++i)
            state.nodes[i] = state.nodes[i + 1];
        state.nodes[--state.count] = {};
        return true;
    }

    bool move (std::uint32_t id, int direction) noexcept
    {
        if (direction != -1 && direction != 1) return false;
        const auto index = indexOf (id);
        if (index >= state.count) return false;
        const auto target = static_cast<std::ptrdiff_t> (index) + direction;
        if (target < 0 || target >= static_cast<std::ptrdiff_t> (state.count)) return false;
        std::swap (state.nodes[index], state.nodes[static_cast<std::size_t> (target)]);
        return true;
    }

    bool setEnabled (std::uint32_t id, bool enabled) noexcept
    {
        auto* node = findMutable (id);
        if (node == nullptr) return false;
        node->enabled = enabled;
        return true;
    }

    bool setParameter (std::uint32_t id, std::size_t index, float value) noexcept
    {
        auto* node = findMutable (id);
        if (node == nullptr || index >= node->parameterCount || ! std::isfinite (value))
            return false;
        node->normalizedParameters[index] = std::clamp (value, 0.0f, 1.0f);
        return true;
    }

    Snapshot snapshot() const noexcept { return state; }

    bool restore (const Snapshot& candidate) noexcept
    {
        if (candidate.version != chainStateVersion || candidate.count > maxChainNodes
            || candidate.nextInstanceId == 0 || candidate.nextInstanceId > maxInstanceId)
            return false;

        Snapshot validated = candidate;
        for (std::size_t i = 0; i < validated.count; ++i)
        {
            auto& node = validated.nodes[i];
            if (node.instanceId == 0 || node.instanceId > maxInstanceId
                || ! isValidType (node.type) || node.parameterCount > maxParametersPerNode)
                return false;
            for (std::size_t j = 0; j < i; ++j)
                if (validated.nodes[j].instanceId == node.instanceId) return false;
            for (auto& value : node.normalizedParameters)
            {
                if (! std::isfinite (value)) return false;
                value = std::clamp (value, 0.0f, 1.0f);
            }
        }

        for (std::size_t i = validated.count; i < maxChainNodes; ++i)
            validated.nodes[i] = {};

        bool nextIdUsed = false;
        for (std::size_t i = 0; i < validated.count; ++i)
            nextIdUsed = nextIdUsed || validated.nodes[i].instanceId == validated.nextInstanceId;
        if (nextIdUsed)
        {
            auto candidateId = validated.nextInstanceId;
            bool found = false;
            for (std::size_t attempt = 0; attempt <= maxChainNodes; ++attempt)
            {
                candidateId = candidateId >= maxInstanceId ? 1u : candidateId + 1u;
                bool used = false;
                for (std::size_t i = 0; i < validated.count; ++i)
                    used = used || validated.nodes[i].instanceId == candidateId;
                if (! used) { validated.nextInstanceId = candidateId; found = true; break; }
            }
            if (! found) return false;
        }
        state = validated;
        return true;
    }

private:
    static bool isValidType (EffectType type) noexcept
    {
        const auto value = static_cast<std::uint8_t> (type);
        return value >= static_cast<std::uint8_t> (EffectType::Overdrive)
            && value <= static_cast<std::uint8_t> (EffectType::Expander);
    }
    std::size_t indexOf (std::uint32_t id) const noexcept
    {
        for (std::size_t i = 0; i < state.count; ++i)
            if (state.nodes[i].instanceId == id) return i;
        return state.count;
    }
    Node* findMutable (std::uint32_t id) noexcept
    {
        const auto index = indexOf (id);
        return index < state.count ? &state.nodes[index] : nullptr;
    }
    std::uint32_t allocateId() noexcept
    {
        auto candidate = state.nextInstanceId;
        for (std::size_t attempt = 0; attempt <= maxChainNodes; ++attempt)
        {
            if (candidate == 0 || candidate > maxInstanceId) candidate = 1;
            bool used = false;
            for (std::size_t i = 0; i < state.count; ++i)
                used = used || state.nodes[i].instanceId == candidate;
            if (! used)
            {
                state.nextInstanceId = candidate >= maxInstanceId ? 1u : candidate + 1u;
                return candidate;
            }
            candidate = candidate >= maxInstanceId ? 1u : candidate + 1u;
        }
        return 0;
    }
    Snapshot state {};
};
} // namespace gbdv::chain
