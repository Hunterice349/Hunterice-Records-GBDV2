#include "DSPMath.h"
#include "EffectChainModel.h"
#include "DriveChainDSP.h"
#include <cmath>
#include <iostream>
#include <limits>

namespace
{
int failures = 0;
void check (bool condition, const char* message)
{
    if (! condition) { std::cerr << "FAIL: " << message << '\n'; ++failures; }
}
void near (float actual, float expected, float tolerance, const char* message)
{
    check (std::abs (actual - expected) <= tolerance, message);
}
}


namespace
{
void runEffectChainModelTests()
{
    using namespace gbdv::chain;
    EffectChainModel chain;
    const auto first = chain.add (EffectType::Fuzz, 5);
    const auto second = chain.add (EffectType::Fuzz, 5);
    const auto third = chain.add (EffectType::Delay, 4);
    check (first != 0 && second != 0 && third != 0, "chain assigns nonzero instance IDs");
    check (first != second, "repeated effect types receive independent IDs");
    check (chain.size() == 3, "chain stores multiple effect instances");
    check (chain.setParameter (first, 0, 0.2f), "first instance parameter can be set");
    check (chain.setParameter (second, 0, 0.8f), "second instance parameter can be set independently");
    check (chain.get (0)->normalizedParameters[0] == 0.2f, "first instance retains its own parameter value");
    check (chain.get (1)->normalizedParameters[0] == 0.8f, "second instance retains its own parameter value");
    check (! chain.setParameter (first, 0, std::numeric_limits<float>::quiet_NaN()), "non-finite parameter values are rejected");
    check (chain.setParameter (first, 1, 4.0f), "finite out-of-range parameter is accepted and clamped");
    check (chain.get (0)->normalizedParameters[1] == 1.0f, "normalized parameter is clamped to one");
    check (! chain.setParameter (first, 5, 0.5f), "parameter index outside node schema is rejected");
    check (chain.move (third, -1), "chain instance can move one position earlier");
    check (chain.get (1)->instanceId == third, "move preserves selected instance identity");
    check (! chain.move (third, 0), "invalid move direction is rejected");
    check (chain.move (third, -1), "chain instance can move to first position");
    check (! chain.move (third, -1), "move beyond chain start is rejected");
    check (chain.setEnabled (second, false), "instance bypass state can be changed");
    check (! chain.setEnabled (999999u, false), "unknown instance cannot be changed");
    check (chain.remove (first), "selected instance can be removed by unique ID");
    check (chain.find (first) == nullptr && chain.find (second) != nullptr, "removal does not remove a repeated sibling");

    const auto saved = chain.snapshot();
    EffectChainModel restored;
    check (restored.restore (saved), "valid versioned chain snapshot restores");
    check (restored.size() == chain.size(), "restored chain has same number of nodes");
    check (restored.get (0)->instanceId == chain.get (0)->instanceId, "restored order and IDs are preserved");
    check (! restored.get (1)->enabled, "restored per-instance bypass state is preserved");
    check (restored.get (1)->normalizedParameters[0] == 0.8f, "restored independent parameters are preserved");

    auto bad = saved;
    bad.nodes[1].instanceId = bad.nodes[0].instanceId;
    check (! restored.restore (bad), "duplicate instance IDs are rejected");
    check (restored.size() == chain.size(), "failed restore leaves previous state intact");
    auto unsupported = saved;
    unsupported.version = chainStateVersion + 1;
    check (! restored.restore (unsupported), "unsupported state version is rejected");

    EffectChainModel bounded;
    for (std::size_t i = 0; i < maxChainNodes; ++i)
        check (bounded.add (EffectType::Chorus, 12) != 0, "chain accepts nodes up to fixed capacity");
    check (bounded.size() == maxChainNodes, "chain capacity is fixed and bounded");
    check (bounded.add (EffectType::Chorus, 1) == 0, "chain rejects nodes beyond fixed capacity");
    check (bounded.add (static_cast<EffectType> (250), 1) == 0, "unknown effect type is rejected");
    check (bounded.add (EffectType::Chorus, 13) == 0, "parameter schema beyond 12 is rejected");
}
}


static void runDriveChainDSPTests()
{
    using namespace gbdv::chain;
    EffectChainModel model;
    const auto od = model.add (EffectType::Overdrive, 4);
    const auto fuzz = model.add (EffectType::Fuzz, 5);
    check (od != 0 && fuzz != 0, "drive chain accepts overdrive and fuzz instances");
    model.setParameter (od, 0, 0.75f);
    model.setParameter (od, 1, 0.55f);
    model.setParameter (od, 2, 1.0f);
    model.setParameter (od, 3, 0.5f);
    model.setParameter (fuzz, 0, 0.8f);
    model.setParameter (fuzz, 1, 0.65f);
    model.setParameter (fuzz, 2, 0.5f);
    model.setParameter (fuzz, 3, 0.5f);
    model.setParameter (fuzz, 4, 0.5f);
    DriveChainDSP dsp;
    dsp.prepare (48000.0);
    dsp.publish (model.snapshot());
    dsp.beginBlock();
    float left = 0.25f, right = -0.2f;
    for (int i = 0; i < 2048; ++i) dsp.processSample (left, right, 2);
    check (std::isfinite (left) && std::isfinite (right), "drive chain outputs remain finite");
    check (std::abs (left - 0.25f) > 1.0e-4f, "drive chain applies enabled processing");
    // When the legacy APVTS effect is active, its matching chain node must not
    // process the same signal a second time.
    EffectChainModel maskedModel;
    const auto maskedOverdrive = maskedModel.add (EffectType::Overdrive, 4);
    maskedModel.setParameter (maskedOverdrive, 0, 0.75f);
    maskedModel.setParameter (maskedOverdrive, 2, 1.0f);
    const auto maskedRing = maskedModel.add (EffectType::RingModulator, 3);
    maskedModel.setParameter (maskedRing, 2, 1.0f);
    const auto maskedCrusher = maskedModel.add (EffectType::Bitcrusher, 4);
    maskedModel.setParameter (maskedCrusher, 0, 0.0f);
    maskedModel.setParameter (maskedCrusher, 2, 1.0f);
    const auto maskedWidener = maskedModel.add (EffectType::StereoWidener, 1);
    maskedModel.setParameter (maskedWidener, 0, 1.0f);
    const auto maskedBass = maskedModel.add (EffectType::BassMono, 2);
    maskedModel.setParameter (maskedBass, 1, 1.0f);
    EffectChainDSP maskedDsp;
    maskedDsp.prepare (48000.0);
    maskedDsp.publish (maskedModel.snapshot());
    maskedDsp.beginBlock();
    float maskedL = 0.25f, maskedR = -0.2f;
    const auto effectBit = [] (EffectType type) { return std::uint32_t { 1 } << static_cast<unsigned> (type); };
    const auto legacyMask = effectBit (EffectType::Overdrive) | effectBit (EffectType::RingModulator)
        | effectBit (EffectType::Bitcrusher) | effectBit (EffectType::StereoWidener) | effectBit (EffectType::BassMono);
    for (int i = 0; i < 128; ++i)
        maskedDsp.processSample (maskedL, maskedR, 2, legacyMask);
    near (maskedL, 0.25f, 1.0e-6f, "legacy-enabled effects suppress duplicate chain processing");
    near (maskedR, -0.2f, 1.0e-6f, "legacy-enabled effects preserve stereo signal without duplicate chain processing");
    model.setEnabled (od, false);
    dsp.publish (model.snapshot());
    dsp.beginBlock();
    left = 0.1f; right = 0.1f;
    for (int i = 0; i < 128; ++i) dsp.processSample (left, right, 2);
    check (std::isfinite (left) && std::isfinite (right), "drive chain bypass remains finite");
    EffectChainModel invalid;
    invalid.add (EffectType::Distortion, 2);
    dsp.publish (invalid.snapshot());
    dsp.beginBlock();
    left = 0.3f; right = -0.3f;
    for (int i = 0; i < 32; ++i) dsp.processSample (left, right, 2);
    check (std::isfinite (left) && std::isfinite (right), "drive chain ignores incomplete parameter layouts safely");

    EffectChainModel dryModel;
    const auto saturation = dryModel.add (EffectType::Saturation, 4);
    dryModel.setParameter (saturation, 2, 0.0f);
    DriveChainDSP dryDsp;
    dryDsp.prepare (48000.0);
    dryDsp.publish (dryModel.snapshot());
    dryDsp.beginBlock();
    left = 0.375f; right = -0.25f;
    for (int i = 0; i < 256; ++i) dryDsp.processSample (left, right, 2);
    near (left, 0.375f, 1.0e-6f, "drive chain zero wet mix preserves left dry signal");
    near (right, -0.25f, 1.0e-6f, "drive chain zero wet mix preserves right dry signal");

    // Repeated instances retain independent settings and contribute in chain order.
    EffectChainModel single;
    const auto oneDrive = single.add (EffectType::Overdrive, 4);
    single.setParameter (oneDrive, 0, 0.2f);
    single.setParameter (oneDrive, 2, 1.0f);
    single.setParameter (oneDrive, 3, 0.5f);
    DriveChainDSP singleDsp;
    singleDsp.prepare (48000.0);
    singleDsp.publish (single.snapshot());
    singleDsp.beginBlock();
    float singleL = 0.42f, singleR = 0.42f;
    for (int i = 0; i < 2048; ++i) singleDsp.processSample (singleL, singleR, 2);

    EffectChainModel repeated;
    const auto firstDrive = repeated.add (EffectType::Overdrive, 4);
    const auto secondDrive = repeated.add (EffectType::Overdrive, 4);
    repeated.setParameter (firstDrive, 0, 0.2f);
    repeated.setParameter (firstDrive, 2, 1.0f);
    repeated.setParameter (firstDrive, 3, 0.5f);
    repeated.setParameter (secondDrive, 0, 0.9f);
    repeated.setParameter (secondDrive, 2, 1.0f);
    repeated.setParameter (secondDrive, 3, 0.5f);
    check (firstDrive != secondDrive, "duplicate DRIVE modules receive unique instance IDs");
    DriveChainDSP repeatedDsp;
    repeatedDsp.prepare (48000.0);
    repeatedDsp.publish (repeated.snapshot());
    repeatedDsp.beginBlock();
    float repeatedL = 0.42f, repeatedR = 0.42f;
    for (int i = 0; i < 2048; ++i) repeatedDsp.processSample (repeatedL, repeatedR, 2);
    check (std::isfinite (repeatedL) && std::abs (repeatedL - singleL) > 1.0e-3f,
           "duplicate DRIVE instances process independently");

    EffectChainModel orderA;
    const auto orderAOverdrive = orderA.add (EffectType::Overdrive, 4);
    const auto orderADistortion = orderA.add (EffectType::Distortion, 5);
    orderA.setParameter (orderAOverdrive, 0, 0.55f); orderA.setParameter (orderAOverdrive, 2, 1.0f);
    orderA.setParameter (orderADistortion, 0, 0.8f); orderA.setParameter (orderADistortion, 1, 0.9f);
    orderA.setParameter (orderADistortion, 3, 1.0f);
    EffectChainModel orderB;
    const auto orderBDistortion = orderB.add (EffectType::Distortion, 5);
    const auto orderBOverdrive = orderB.add (EffectType::Overdrive, 4);
    orderB.setParameter (orderBDistortion, 0, 0.8f); orderB.setParameter (orderBDistortion, 1, 0.9f);
    orderB.setParameter (orderBDistortion, 3, 1.0f);
    orderB.setParameter (orderBOverdrive, 0, 0.55f); orderB.setParameter (orderBOverdrive, 2, 1.0f);
    DriveChainDSP orderADsp, orderBDsp;
    orderADsp.prepare (48000.0); orderBDsp.prepare (48000.0);
    orderADsp.publish (orderA.snapshot()); orderBDsp.publish (orderB.snapshot());
    orderADsp.beginBlock(); orderBDsp.beginBlock();
    float orderAL = 0.31f, orderAR = 0.31f, orderBL = 0.31f, orderBR = 0.31f;
    for (int i = 0; i < 2048; ++i)
    {
        orderADsp.processSample (orderAL, orderAR, 2);
        orderBDsp.processSample (orderBL, orderBR, 2);
    }
    check (std::isfinite (orderAL) && std::isfinite (orderBL), "DRIVE chain ordering outputs remain finite");
    check (std::abs (orderAL - orderBL) > 1.0e-4f, "DRIVE chain order changes serial signal path");
    // MODULATOR nodes share the same ordered dispatcher as DRIVE nodes.
    EffectChainModel modulation;
    const auto tremolo = modulation.add (EffectType::Tremolo, 4);
    const auto phaser = modulation.add (EffectType::Phaser, 5);
    check (tremolo != 0 && phaser != 0, "unified chain accepts Tremolo and Phaser nodes");
    modulation.setParameter (tremolo, 0, 0.45f);
    modulation.setParameter (tremolo, 1, 0.85f);
    modulation.setParameter (tremolo, 3, 1.0f);
    modulation.setParameter (phaser, 0, 0.55f);
    modulation.setParameter (phaser, 1, 0.8f);
    modulation.setParameter (phaser, 2, 0.6f);
    modulation.setParameter (phaser, 3, 0.75f);
    EffectChainDSP modulationDsp;
    modulationDsp.prepare (48000.0);
    modulationDsp.publish (modulation.snapshot());
    modulationDsp.beginBlock();
    // Feed identical channel signals: any output difference must come from the
    // stereo LFO/all-pass phase spread, not from different input samples.
    float modL = 0.4f, modR = 0.4f;
    for (int i = 0; i < 4096; ++i)
    {
        // Use the same mono source sample on both sides for every frame.
        // This measures stereo modulation rather than feeding back prior test outputs.
        modL = modR = 0.4f;
        modulationDsp.processSample (modL, modR, 2);
        check (std::isfinite (modL) && std::isfinite (modR), "Tremolo and Phaser remain finite over sustained processing");
    }
    check (std::abs (modL - modR) > 1.0e-4f, "stereo modulation keeps independent channel response");
    near (EffectChainDSP::maximumModulationDelayMs (EffectType::Chorus), 30.0f, 1.0e-6f,
          "Chorus retains its full 24 ms base plus 6 ms modulation range");
    near (EffectChainDSP::maximumModulationDelayMs (EffectType::Flanger), 8.0f, 1.0e-6f,
          "Flanger delay range remains bounded");
    near (EffectChainDSP::maximumModulationDelayMs (EffectType::Vibrato), 17.0f, 1.0e-6f,
          "Vibrato retains its full 12 ms base plus 5 ms modulation range");
    check (EffectChainDSP::maximumModulationDelayMs (EffectType::Chorus) * 0.001f * 192000.0f
               < 8192.0f - 3.0f,
           "Chorus maximum delay fits the 192 kHz delay pool");

    // Delay-based Chorus, Flanger and Vibrato use independent per-instance
    // buffers, fractional reads and bounded feedback at the maximum rate.
    for (const auto type : { EffectType::Chorus, EffectType::Flanger, EffectType::Vibrato })
    {
        EffectChainModel delayMod;
        const auto id = delayMod.add (type, 5);
        check (id != 0, "delay modulator node is accepted");
        delayMod.setParameter (id, 0, 0.65f);
        delayMod.setParameter (id, 1, 0.8f);
        delayMod.setParameter (id, 2, 0.65f);
        delayMod.setParameter (id, 3, 1.0f);
        delayMod.setParameter (id, 4, 0.5f);
        EffectChainDSP delayModDsp;
        delayModDsp.prepare (192000.0);
        delayModDsp.publish (delayMod.snapshot());
        delayModDsp.beginBlock();
        float l = 0.3f, r = 0.3f, maxDiff = 0.0f;
        for (int n = 0; n < 8192; ++n)
        {
            const float source = 0.3f * std::sin (6.28318530718f * 440.0f * static_cast<float> (n) / 192000.0f);
            l = r = source;
            delayModDsp.processSample (l, r, 2);
            check (std::isfinite (l) && std::isfinite (r), "delay modulator remains finite at 192 kHz");
            maxDiff = std::max (maxDiff, std::abs (l - r));
        }
        check (maxDiff > 1.0e-5f, "delay modulator provides stereo phase spread");
    }


    EffectChainModel tremoloDry;
    const auto dryTremolo = tremoloDry.add (EffectType::Tremolo, 4);
    tremoloDry.setParameter (dryTremolo, 1, 0.0f);
    tremoloDry.setParameter (dryTremolo, 3, 1.0f);
    EffectChainDSP tremoloDryDsp;
    tremoloDryDsp.prepare (48000.0);
    tremoloDryDsp.publish (tremoloDry.snapshot());
    tremoloDryDsp.beginBlock();
    float dryModL = 0.375f, dryModR = -0.25f;
    for (int i = 0; i < 128; ++i)
        tremoloDryDsp.processSample (dryModL, dryModR, 2);
    near (dryModL, 0.375f, 1.0e-6f, "Tremolo zero depth is transparent on left");
    near (dryModR, -0.25f, 1.0e-6f, "Tremolo zero depth is transparent on right");

    EffectChainModel driveThenTremolo;
    const auto driveFirst = driveThenTremolo.add (EffectType::Overdrive, 4);
    const auto tremoloSecond = driveThenTremolo.add (EffectType::Tremolo, 4);
    driveThenTremolo.setParameter (driveFirst, 0, 0.8f);
    driveThenTremolo.setParameter (driveFirst, 2, 1.0f);
    driveThenTremolo.setParameter (tremoloSecond, 0, 0.65f);
    driveThenTremolo.setParameter (tremoloSecond, 1, 0.9f);
    driveThenTremolo.setParameter (tremoloSecond, 3, 1.0f);
    EffectChainModel tremoloThenDrive;
    const auto tremoloFirst = tremoloThenDrive.add (EffectType::Tremolo, 4);
    const auto driveSecond = tremoloThenDrive.add (EffectType::Overdrive, 4);
    tremoloThenDrive.setParameter (tremoloFirst, 0, 0.65f);
    tremoloThenDrive.setParameter (tremoloFirst, 1, 0.9f);
    tremoloThenDrive.setParameter (tremoloFirst, 3, 1.0f);
    tremoloThenDrive.setParameter (driveSecond, 0, 0.8f);
    tremoloThenDrive.setParameter (driveSecond, 2, 1.0f);
    EffectChainDSP driveModA, driveModB;
    driveModA.prepare (48000.0); driveModB.prepare (48000.0);
    driveModA.publish (driveThenTremolo.snapshot());
    driveModB.publish (tremoloThenDrive.snapshot());
    driveModA.beginBlock(); driveModB.beginBlock();
    float driveModAL = 0.29f, driveModAR = 0.29f, driveModBL = 0.29f, driveModBR = 0.29f;
    for (int i = 0; i < 4096; ++i)
    {
        driveModA.processSample (driveModAL, driveModAR, 2);
        driveModB.processSample (driveModBL, driveModBR, 2);
    }
    check (std::isfinite (driveModAL) && std::isfinite (driveModBL), "mixed DRIVE/MODULATOR ordering remains finite");
    check (std::abs (driveModAL - driveModBL) > 1.0e-4f,
           "DRIVE and MODULATOR nodes obey their shared serial chain order");

    // Ring modulation and bit reduction are active ordered-chain DSP nodes.
    EffectChainModel ringModel;
    const auto ringId = ringModel.add (EffectType::RingModulator, 3);
    ringModel.setParameter (ringId, 0, 0.45f); // carrier around 911 Hz
    ringModel.setParameter (ringId, 1, 0.5f);  // stereo phase spread
    ringModel.setParameter (ringId, 2, 1.0f);
    EffectChainDSP ringDsp;
    ringDsp.prepare (48000.0);
    ringDsp.publish (ringModel.snapshot());
    ringDsp.beginBlock();
    float ringLeft = 0.0f, ringRight = 0.0f, ringDifference = 0.0f;
    for (int i = 0; i < 4096; ++i)
    {
        const float source = 0.5f * std::sin (6.28318530718f * 220.0f * static_cast<float> (i) / 48000.0f);
        ringLeft = ringRight = source;
        ringDsp.processSample (ringLeft, ringRight, 2);
        check (std::isfinite (ringLeft) && std::isfinite (ringRight), "chain ring modulator remains finite");
        ringDifference = std::max (ringDifference, std::abs (ringLeft - ringRight));
    }
    check (ringDifference > 0.05f, "ring modulator creates stereo carrier phase spread");

    EffectChainModel ringDryModel;
    const auto ringDryId = ringDryModel.add (EffectType::RingModulator, 3);
    ringDryModel.setParameter (ringDryId, 2, 0.0f);
    EffectChainDSP ringDryDsp;
    ringDryDsp.prepare (48000.0);
    ringDryDsp.publish (ringDryModel.snapshot());
    ringDryDsp.beginBlock();
    float ringDryL = 0.37f, ringDryR = -0.22f;
    for (int i = 0; i < 32; ++i) ringDryDsp.processSample (ringDryL, ringDryR, 2);
    near (ringDryL, 0.37f, 1.0e-5f, "ring modulator zero mix preserves left dry signal");
    near (ringDryR, -0.22f, 1.0e-5f, "ring modulator zero mix preserves right dry signal");

    EffectChainModel crusherModel;
    const auto crusherId = crusherModel.add (EffectType::Bitcrusher, 4);
    crusherModel.setParameter (crusherId, 0, 0.0f); // 4-bit quantization
    crusherModel.setParameter (crusherId, 1, 0.5f); // approximately 17x sample hold
    crusherModel.setParameter (crusherId, 2, 1.0f);
    EffectChainDSP crusherDsp;
    crusherDsp.prepare (48000.0);
    crusherDsp.publish (crusherModel.snapshot());
    crusherDsp.beginBlock();
    float crusherL = 0.0f, crusherR = 0.0f;
    float previousCrusher = 100.0f;
    bool sawHeldSamples = false;
    for (int i = 0; i < 2048; ++i)
    {
        const float source = 0.8f * std::sin (6.28318530718f * 997.0f * static_cast<float> (i) / 48000.0f);
        crusherL = crusherR = source;
        crusherDsp.processSample (crusherL, crusherR, 2);
        check (std::isfinite (crusherL) && std::isfinite (crusherR), "chain bitcrusher remains finite");
        if (i > 0 && crusherL == previousCrusher) sawHeldSamples = true;
        previousCrusher = crusherL;
    }
    check (sawHeldSamples, "bitcrusher performs sample-rate reduction with held samples");

    // Stereo width and low-frequency mono are active ordered-chain DSP nodes.
    EffectChainModel widthModel;
    const auto widthId = widthModel.add (EffectType::StereoWidener, 1);
    widthModel.setParameter (widthId, 0, 1.0f); // 200% width
    EffectChainDSP widthDsp;
    widthDsp.prepare (48000.0);
    widthDsp.publish (widthModel.snapshot());
    widthDsp.beginBlock();
    float widthL = 0.5f, widthR = -0.5f;
    widthDsp.processSample (widthL, widthR, 2);
    near (widthL, 1.0f, 1.0e-5f, "chain stereo widener expands left side");
    near (widthR, -1.0f, 1.0e-5f, "chain stereo widener expands right side");

    EffectChainModel bassModel;
    const auto bassId = bassModel.add (EffectType::BassMono, 2);
    bassModel.setParameter (bassId, 0, 0.5f); // 155 Hz crossover
    bassModel.setParameter (bassId, 1, 1.0f); // full low-band fold
    EffectChainDSP bassDsp;
    bassDsp.prepare (48000.0);
    bassDsp.publish (bassModel.snapshot());
    bassDsp.beginBlock();
    float bassSideBefore = 0.0f, bassSideAfter = 0.0f;
    for (int i = 0; i < 48000; ++i)
    {
        const float low = 0.5f * std::sin (6.28318530718f * 80.0f * static_cast<float> (i) / 48000.0f);
        float bassL = low, bassR = -low;
        bassSideBefore = std::max (bassSideBefore, std::abs (bassL - bassR));
        bassDsp.processSample (bassL, bassR, 2);
        check (std::isfinite (bassL) && std::isfinite (bassR), "chain bass mono remains finite");
        if (i > 24000) bassSideAfter = std::max (bassSideAfter, std::abs (bassL - bassR));
    }
    const float bassSideRatio = bassSideBefore > 0.0f ? bassSideAfter / bassSideBefore : 1.0f;
    if (! (bassSideRatio < 0.25f))
        std::cerr << "Bass Mono measured low-band side ratio: " << bassSideRatio << '\n';
    check (bassSideRatio < 0.25f, "bass mono folds low-frequency side toward mono");

    // AutoPan is a real stereo image movement effect in the ordered chain.
    EffectChainModel autoPanModel;
    const auto autoPanId = autoPanModel.add (EffectType::AutoPan, 4);
    autoPanModel.setParameter (autoPanId, 0, (1.0f - 0.05f) / 9.95f); // 1 Hz
    autoPanModel.setParameter (autoPanId, 1, 1.0f); // full depth
    autoPanModel.setParameter (autoPanId, 2, 1.0f); // full stereo movement
    autoPanModel.setParameter (autoPanId, 3, 1.0f); // full wet
    EffectChainDSP autoPanDsp;
    autoPanDsp.prepare (48000.0);
    autoPanDsp.publish (autoPanModel.snapshot());
    autoPanDsp.beginBlock();
    float autoPanDifference = 0.0f;
    for (int i = 0; i < 48000; ++i)
    {
        float panL = 0.5f, panR = 0.5f;
        autoPanDsp.processSample (panL, panR, 2);
        check (std::isfinite (panL) && std::isfinite (panR), "chain auto pan remains finite");
        if (i > 12000)
            autoPanDifference = std::max (autoPanDifference, std::abs (panL - panR));
    }
    check (autoPanDifference > 0.3f, "chain auto pan moves signal across stereo field");

    // Stereo Delay uses a bounded preallocated pool and independent per-instance state.
    EffectChainModel delayModel;
    const auto delayId = delayModel.add (EffectType::Delay, 4);
    delayModel.setParameter (delayId, 0, (800.0f - 1.0f) / 7999.0f); // 100 ms at 8 kHz
    delayModel.setParameter (delayId, 1, 0.5f); // 0.46 feedback
    delayModel.setParameter (delayId, 2, 1.0f); // maximum tone cutoff
    delayModel.setParameter (delayId, 3, 1.0f); // fully wet
    EffectChainDSP delayDsp;
    delayDsp.prepare (8000.0);
    delayDsp.publish (delayModel.snapshot());
    delayDsp.beginBlock();
    float firstEchoL = 0.0f, firstEchoR = 0.0f, secondEchoL = 0.0f;
    for (int i = 0; i <= 1600; ++i)
    {
        float delayL = i == 0 ? 1.0f : 0.0f;
        float delayR = 0.0f;
        delayDsp.processSample (delayL, delayR, 2);
        if (i == 800) { firstEchoL = delayL; firstEchoR = delayR; }
        if (i == 1600) secondEchoL = delayL;
        check (std::isfinite (delayL) && std::isfinite (delayR), "chain delay remains finite");
    }
    check (firstEchoL > 0.95f, "chain delay produces the first echo at the requested time");
    near (firstEchoR, 0.0f, 1.0e-6f, "chain delay keeps stereo channels independent");
    check (secondEchoL > 0.35f && secondEchoL < 0.60f,
           "chain delay feedback produces a controlled second echo");

    EffectChainModel dryDelayModel;
    const auto dryDelayId = dryDelayModel.add (EffectType::Delay, 4);
    dryDelayModel.setParameter (dryDelayId, 3, 0.0f); // zero wet mix
    EffectChainDSP dryDelayDsp;
    dryDelayDsp.prepare (48000.0);
    dryDelayDsp.publish (dryDelayModel.snapshot());
    dryDelayDsp.beginBlock();
    float dryDelayL = 0.375f, dryDelayR = -0.25f;
    dryDelayDsp.processSample (dryDelayL, dryDelayR, 2);
    near (dryDelayL, 0.375f, 1.0e-7f, "chain delay zero mix preserves left dry signal");
    near (dryDelayR, -0.25f, 1.0e-7f, "chain delay zero mix preserves right dry signal");

    EffectChainModel monoDelayModel;
    const auto monoDelayId = monoDelayModel.add (EffectType::Delay, 4);
    monoDelayModel.setParameter (monoDelayId, 0, (960.0f - 1.0f) / 47999.0f);
    monoDelayModel.setParameter (monoDelayId, 2, 1.0f);
    monoDelayModel.setParameter (monoDelayId, 3, 1.0f);
    EffectChainDSP monoDelayDsp;
    monoDelayDsp.prepare (48000.0);
    monoDelayDsp.publish (monoDelayModel.snapshot());
    monoDelayDsp.beginBlock();
    float monoEcho = 0.0f;
    for (int i = 0; i <= 960; ++i)
    {
        float sample = i == 0 ? 0.75f : 0.0f;
        float unusedRight = 0.0f;
        monoDelayDsp.processSample (sample, unusedRight, 1);
        if (i == 960) monoEcho = sample;
        check (std::isfinite (sample), "chain mono delay remains finite");
    }
    check (monoEcho > 0.70f, "chain mono delay returns an echo at the configured time");

    // Dynamics modules now run as real nodes in the same ordered chain.
    EffectChainModel compressorModel;
    const auto compressor = compressorModel.add (EffectType::Compressor, 5);
    compressorModel.setParameter (compressor, 0, 0.50f); // -30 dB threshold
    compressorModel.setParameter (compressor, 1, 0.50f); // 10.5:1 ratio
    compressorModel.setParameter (compressor, 2, 0.25f); // attack
    compressorModel.setParameter (compressor, 3, 0.20f); // release
    compressorModel.setParameter (compressor, 4, 0.50f); // +6 dB makeup
    EffectChainDSP compressorDsp;
    compressorDsp.prepare (48000.0);
    compressorDsp.publish (compressorModel.snapshot());
    compressorDsp.beginBlock();
    float compressedL = 0.9f, compressedR = 0.9f;
    for (int i = 0; i < 24000; ++i)
    {
        compressedL = compressedR = 0.9f;
        compressorDsp.processSample (compressedL, compressedR, 2);
    }
    check (std::isfinite (compressedL) && compressedL < 0.9f,
           "chain compressor reduces a sustained above-threshold signal");
    near (compressedL, compressedR, 1.0e-5f, "chain compressor links neither channel state nor output unexpectedly");

    // Stereo-linked dynamics must apply one shared gain even when channel levels differ.
    EffectChainModel linkedCompressorModel;
    const auto linkedCompressor = linkedCompressorModel.add (EffectType::Compressor, 5);
    linkedCompressorModel.setParameter (linkedCompressor, 0, 0.50f);
    linkedCompressorModel.setParameter (linkedCompressor, 1, 0.50f);
    linkedCompressorModel.setParameter (linkedCompressor, 2, 0.25f);
    linkedCompressorModel.setParameter (linkedCompressor, 3, 0.20f);
    linkedCompressorModel.setParameter (linkedCompressor, 4, 0.50f);
    EffectChainDSP linkedCompressorDsp;
    linkedCompressorDsp.prepare (48000.0);
    linkedCompressorDsp.publish (linkedCompressorModel.snapshot());
    linkedCompressorDsp.beginBlock();
    float linkedLeft = 0.8f, linkedRight = 0.2f;
    for (int i = 0; i < 24000; ++i)
    {
        linkedLeft = 0.8f;
        linkedRight = 0.2f;
        linkedCompressorDsp.processSample (linkedLeft, linkedRight, 2);
    }
    near (linkedLeft / linkedRight, 4.0f, 1.0e-4f,
          "stereo-linked compressor preserves left/right balance under asymmetric input");

    EffectChainModel limiterModel;
    const auto limiter = limiterModel.add (EffectType::Limiter, 2);
    limiterModel.setParameter (limiter, 0, 0.50f); // -6 dBFS ceiling
    limiterModel.setParameter (limiter, 1, 0.25f); // release
    EffectChainDSP limiterDsp;
    limiterDsp.prepare (48000.0);
    limiterDsp.publish (limiterModel.snapshot());
    limiterDsp.beginBlock();
    float limitedPeak = 0.0f;
    for (int i = 0; i < 24000; ++i)
    {
        float l = 0.95f, r = -0.95f;
        limiterDsp.processSample (l, r, 2);
        if (i > 12000) limitedPeak = std::max (limitedPeak, std::max (std::abs (l), std::abs (r)));
        check (std::isfinite (l) && std::isfinite (r), "chain limiter remains finite on sustained stereo input");
    }
    check (limitedPeak <= 0.505f, "chain limiter holds sustained signal below its -6 dBFS ceiling");

    EffectChainModel expanderModel;
    const auto expander = expanderModel.add (EffectType::Expander, 5);
    expanderModel.setParameter (expander, 0, 0.65f);
    expanderModel.setParameter (expander, 1, 0.45f);
    expanderModel.setParameter (expander, 2, 0.5f);
    expanderModel.setParameter (expander, 3, 0.2f);
    expanderModel.setParameter (expander, 4, 0.35f);
    EffectChainDSP expanderDsp;
    expanderDsp.prepare (48000.0);
    expanderDsp.publish (expanderModel.snapshot());
    expanderDsp.beginBlock();
    float expandedFinal = 0.05f;
    for (int i = 0; i < 24000; ++i)
    {
        float l = 0.05f, r = -0.05f;
        expanderDsp.processSample (l, r, 2);
        expandedFinal = l;
        check (std::isfinite (l) && std::isfinite (r), "chain expander remains finite");
    }
    check (std::abs (expandedFinal) < 0.05f, "chain expander applies its configured downward range below threshold");

    EffectChainModel eqModel;
    const auto eq = eqModel.add (EffectType::ParametricEQ, 4);
    eqModel.setParameter (eq, 0, 0.5f);
    eqModel.setParameter (eq, 1, 0.35f);
    eqModel.setParameter (eq, 2, 0.9f);
    eqModel.setParameter (eq, 3, 1.0f);
    EffectChainDSP eqDsp;
    eqDsp.prepare (48000.0);
    eqDsp.publish (eqModel.snapshot());
    eqDsp.beginBlock();
    float eqPeak = 0.0f;
    for (int i = 0; i < 12000; ++i)
    {
        float l = std::sin (6.28318530718f * 600.0f * static_cast<float> (i) / 48000.0f);
        float r = l;
        eqDsp.processSample (l, r, 2);
        if (i > 6000) eqPeak = std::max (eqPeak, std::abs (l));
        check (std::isfinite (l) && std::isfinite (r), "chain parametric EQ remains finite");
    }
    check (eqPeak > 1.05f, "chain parametric EQ applies its boost in the selected band");

}

int main()
{
    runDriveChainDSPTests();
    runEffectChainModelTests();
    using namespace gbdv::dsp;
    // Compressor: unity below knee; exact endpoints and continuous transition.
    near (compressorGainReductionDb (-3.01f, 4.0f, 6.0f), 0.0f, 1.0e-6f, "compressor below knee");
    near (compressorGainReductionDb (-3.0f, 4.0f, 6.0f), 0.0f, 1.0e-6f, "compressor lower knee boundary");
    near (compressorGainReductionDb (3.0f, 4.0f, 6.0f), 2.25f, 1.0e-5f, "compressor upper knee boundary");
    near (compressorGainReductionDb (12.0f, 4.0f, 6.0f), 9.0f, 1.0e-5f, "compressor ratio curve");
    near (compressorGainReductionDb (12.0f, 1.0f, 6.0f), 0.0f, 1.0e-6f, "compressor 1:1 unity");
    near (compressorGainReductionDb (0.0f, 4.0f, 0.0f), 0.0f, 1.0e-6f, "hard-knee threshold boundary");

    // Expander: threshold, ratio and range edge cases.
    near (expanderGainDb (-20.0f, -20.0f, 4.0f, 24.0f), 0.0f, 1.0e-6f, "expander at threshold");
    near (expanderGainDb (-30.0f, -20.0f, 1.0f, 24.0f), 0.0f, 1.0e-6f, "expander 1:1 unity");
    near (expanderGainDb (-30.0f, -20.0f, 4.0f, 0.0f), 0.0f, 1.0e-6f, "expander zero range");
    near (expanderGainDb (-60.0f, -20.0f, 4.0f, 24.0f), -24.0f, 1.0e-6f, "expander range floor");
    near (expanderGainDb (-25.0f, -20.0f, 3.0f, 24.0f), -10.0f, 1.0e-6f, "expander ratio curve");

    // Limiter gain must put the detected peak at or below the requested ceiling.
    near (limiterGainForPeak (0.5f, 0.8f), 1.0f, 1.0e-6f, "limiter below ceiling unity");
    near (limiterGainForPeak (1.0f, 0.5f), 0.5f, 1.0e-6f, "limiter ceiling ratio");
    near (1.0f * limiterGainForPeak (1.0f, 0.5f), 0.5f, 1.0e-6f, "limiter peak at ceiling");
    near (limiterGainForPeak (1.0f, 0.0f), 1.0f, 1.0e-6f, "limiter invalid zero ceiling safe");

    // Overdrive: unity-scale reference, saturation and finite output for extreme samples.
    near (overdriveSample (1.0f, 1.0f), 1.0f, 1.0e-6f, "overdrive unity reference");
    near (overdriveSample (0.0f, 8.0f), 0.0f, 1.0e-6f, "overdrive zero input");
    check (overdriveSample (0.8f, 3.0f) < 1.0f, "overdrive soft clipping");
    check (std::isfinite (overdriveSample (64.0f, 31.6f)), "overdrive finite extreme input");

    // Distortion transfer-curve boundaries, symmetry and shape range.
    near (distortionSample (0.0f, 4.0f, 0.5f), 0.0f, 1.0e-6f, "distortion zero input");
    near (distortionSample (0.25f, 1.0f, 1.0f), 0.25f, 1.0e-6f, "distortion hard clip below threshold");
    near (distortionSample (2.0f, 2.0f, 1.0f), 1.0f, 1.0e-6f, "distortion hard clip ceiling");
    check (distortionSample (0.25f, 4.0f, 0.0f) < distortionSample (0.25f, 4.0f, 1.0f), "distortion shape endpoints differ");
    near (distortionSample (-0.4f, 5.0f, 0.35f), -distortionSample (0.4f, 5.0f, 0.35f), 1.0e-6f, "distortion symmetry");
    check (std::isfinite (distortionSample (64.0f, 63.1f, 0.5f)), "distortion finite extreme input");
    near (distortionSample (0.5f, 4.0f, -1.0f), distortionSample (0.5f, 4.0f, 0.0f), 1.0e-6f, "distortion shape lower clamp");
    near (distortionSample (0.5f, 4.0f, 2.0f), distortionSample (0.5f, 4.0f, 1.0f), 1.0e-6f, "distortion shape upper clamp");

    // Fuzz: symmetric at neutral bias, even-harmonic asymmetry away from centre.
    near (fuzzSample (0.0f, 8.0f, 0.7f), 0.0f, 1.0e-6f, "fuzz zero input has no DC offset");
    near (fuzzSample (0.35f, 5.0f, 0.0f), -fuzzSample (-0.35f, 5.0f, 0.0f), 1.0e-6f, "fuzz neutral bias symmetry");
    check (std::abs (fuzzSample (0.35f, 5.0f, 0.8f) + fuzzSample (-0.35f, 5.0f, 0.8f)) > 1.0e-3f,
        "fuzz bias creates asymmetric harmonics");
    check (std::isfinite (fuzzSample (64.0f, 63.1f, 1.0f)), "fuzz finite extreme input");
    near (fuzzSample (0.5f, 4.0f, -2.0f), fuzzSample (0.5f, 4.0f, -1.0f), 1.0e-6f, "fuzz bias lower clamp");
    near (fuzzSample (0.5f, 4.0f, 2.0f), fuzzSample (0.5f, 4.0f, 1.0f), 1.0e-6f, "fuzz bias upper clamp");

    near (harmonicExciterDelta (0.0f, 4.0f, 0.5f), 0.0f, 1.0e-6f, "exciter silence remains silent");
    near (harmonicExciterDelta (0.2f, 1.0f, 0.5f), 0.0f, 1.0e-6f, "exciter unity drive adds no harmonics");
    check (std::isfinite (harmonicExciterDelta (0.8f, 8.0f, 0.8f)), "exciter output remains finite");
    check (std::abs (harmonicExciterDelta (0.8f, 8.0f, 0.8f)) > std::abs (harmonicExciterDelta (0.8f, 2.0f, 0.8f)), "exciter drive increases harmonic delta");
    near (harmonicExciterDelta (0.8f, 8.0f, -1.0f), harmonicExciterDelta (0.8f, 8.0f, 0.0f), 1.0e-6f, "exciter warmth lower clamp");
    near (harmonicExciterDelta (std::numeric_limits<float>::infinity(), 8.0f, 0.5f), 0.0f, 1.0e-6f, "exciter rejects non-finite input");

    near (saturationSample (0.0f, 8.0f, 0.5f), 0.0f, 1.0e-6f, "saturation zero input");
    near (saturationSample (0.2f, 5.0f, 0.5f), -saturationSample (-0.2f, 5.0f, 0.5f), 1.0e-6f, "saturation odd symmetry");
    check (std::abs (saturationSample (1.0f, 12.0f, 0.5f)) < 1.0f, "saturation bounded peak");
    check (std::abs (saturationSample (64.0f, 31.6f, 0.5f)) <= 1.0001f, "saturation finite asymptote");
    check (saturationSample (0.1f, 12.0f, 0.5f) < saturationSample (0.5f, 12.0f, 0.5f)
        && saturationSample (0.5f, 12.0f, 0.5f) < saturationSample (1.0f, 12.0f, 0.5f), "saturation monotonic curve");
    check (std::abs (saturationSample (0.7f, 12.0f, 0.0f) - saturationSample (0.7f, 12.0f, 1.0f)) > 1.0e-3f, "saturation warmth changes curve");
    check (std::isfinite (saturationSample (64.0f, 63.0f, 0.2f)), "saturation finite extreme input");

    near (chorusModulationDelayMs (15.0f, 5.0f, 0.0f), 15.0f, 1.0e-5f, "chorus centre delay");
    near (chorusModulationDelayMs (15.0f, 5.0f, 1.5707963f), 20.0f, 1.0e-4f, "chorus maximum modulation");
    near (chorusModulationDelayMs (15.0f, 5.0f, -1.5707963f), 10.0f, 1.0e-4f, "chorus minimum modulation");
    near (chorusModulationDelayMs (2.0f, 8.0f, -1.5707963f), 1.0f, 1.0e-5f, "chorus minimum delay clamp");
    near (linearInterpolate (0.0f, 1.0f, 0.5f), 0.5f, 1.0e-6f, "chorus fractional interpolation");
    near (linearInterpolate (1.0f, 3.0f, 0.0f), 1.0f, 1.0e-6f, "chorus interpolation start");
    near (linearInterpolate (1.0f, 3.0f, 1.0f), 3.0f, 1.0e-6f, "chorus interpolation end");
    near (vibratoDelayMs (2.0f, 0.0f), 5.0f, 1.0e-6f, "vibrato centre delay");
    near (vibratoDelayMs (2.0f, 1.5707963f), 7.0f, 1.0e-4f, "vibrato maximum delay");
    near (vibratoDelayMs (2.0f, -1.5707963f), 3.0f, 1.0e-4f, "vibrato minimum delay");
    near (vibratoDelayMs (8.0f, 1.5707963f), 10.0f, 1.0e-6f, "vibrato depth clamp");
    near (vibratoDelayMs (2.0f, std::numeric_limits<float>::infinity()), 5.0f, 1.0e-6f, "vibrato invalid phase fallback");
    near (flangerModulationDelayMs (2.0f, 1.0f, 0.0f), 2.0f, 1.0e-6f, "flanger centre delay");
    near (flangerModulationDelayMs (2.0f, 1.0f, 1.5707963f), 3.0f, 1.0e-4f, "flanger maximum sweep");
    near (flangerModulationDelayMs (2.0f, 1.0f, -1.5707963f), 1.0f, 1.0e-4f, "flanger minimum sweep");
    near (flangerModulationDelayMs (0.1f, 0.0f, 0.0f), 0.2f, 1.0e-6f, "flanger minimum delay clamp");
    near (flangerModulationDelayMs (14.0f, 5.0f, 1.5707963f), 15.0f, 1.0e-4f, "flanger maximum delay clamp");
    near (flangerFeedbackSample (1.0f, 0.5f, 0.5f), 1.25f, 1.0e-6f, "flanger positive feedback");
    near (flangerFeedbackSample (1.0f, 0.5f, -0.5f), 0.75f, 1.0e-6f, "flanger negative feedback");
    near (flangerFeedbackSample (1.0f, 100.0f, 1.0f), 64.0f, 1.0e-6f, "flanger feedback safety clamp");
    float allpassX = 0.0f, allpassY = 0.0f;
    near (phaserAllpassSample (1.0f, 0.0f, allpassX, allpassY), 0.0f, 1.0e-6f, "phaser zero coefficient first sample");
    near (phaserAllpassSample (0.0f, 0.0f, allpassX, allpassY), 1.0f, 1.0e-6f, "phaser zero coefficient one-sample delay");
    near (phaserAllpassSample (0.0f, 0.0f, allpassX, allpassY), 0.0f, 1.0e-6f, "phaser zero coefficient tail");
    allpassX = allpassY = 0.0f;
    check (std::isfinite (phaserAllpassSample (1.0f, 0.98f, allpassX, allpassY)), "phaser positive coefficient finite");
    check (std::isfinite (phaserAllpassSample (-1.0f, -0.98f, allpassX, allpassY)), "phaser negative coefficient finite");
    float clampedX = 0.0f, clampedY = 0.0f, boundedX = 0.0f, boundedY = 0.0f;
    near (phaserAllpassSample (1.0f, 5.0f, clampedX, clampedY), phaserAllpassSample (1.0f, 0.98f, boundedX, boundedY), 1.0e-6f, "phaser coefficient upper clamp");
    near (tremoloLfo (0.0f, 0.0f), 0.0f, 1.0e-6f, "tremolo sine phase zero");
    near (tremoloLfo (0.5f, 0.0f), 1.0f, 1.0e-6f, "tremolo sine peak");
    near (tremoloLfo (0.25f, 1.0f), 0.5f, 1.0e-6f, "tremolo triangle midpoint");
    near (tremoloLfo (0.25f, 2.0f), 1.0f, 1.0e-6f, "tremolo square high state");
    near (tremoloLfo (0.75f, 2.0f), 0.0f, 1.0e-6f, "tremolo square low state");
    check (std::isfinite (tremoloLfo (1000000.25f, 2.0f)), "tremolo large phase finite");
    near (reverbFeedbackForRt60 (0.05f, 5.0f, 0.97f), std::pow (10.0f, -0.03f), 1.0e-5f, "hall feedback follows RT60 decay");
    check (reverbFeedbackForRt60 (0.05f, 15.0f, 0.97f) > reverbFeedbackForRt60 (0.05f, 1.0f, 0.97f), "hall longer decay increases feedback");
    near (reverbFeedbackForRt60 (0.05f, 5.0f, 0.5f), 0.5f, 1.0e-6f, "hall feedback respects stability cap");
    near (reverbFeedbackForRt60 (std::numeric_limits<float>::infinity(), 5.0f, 0.97f), 0.0f, 1.0e-6f, "hall feedback rejects non-finite delay");
    near (delayFeedbackSample (1.0f, 0.5f, 0.5f), 1.25f, 1.0e-6f, "delay positive feedback");
    near (delayFeedbackSample (1.0f, 0.5f, 2.0f), 1.475f, 1.0e-6f, "delay feedback upper clamp");
    near (delayFeedbackSample (1.0f, 0.5f, -1.0f), 1.0f, 1.0e-6f, "delay feedback lower clamp");
    near (delayMixSample (1.0f, 0.0f, 0.0f), 1.0f, 1.0e-6f, "delay dry mix");
    near (delayMixSample (1.0f, 0.0f, 1.0f), 0.0f, 1.0e-6f, "delay wet mix");
    near (delayMixSample (1.0f, 0.0f, 0.5f), 0.5f, 1.0e-6f, "delay half mix");
    check (std::isfinite (delayFeedbackSample (1.0f, std::numeric_limits<float>::infinity(), 0.5f)), "delay invalid feedback finite");
    near (onePoleLowpassCoefficient (100.0f, 48000.0f), onePoleLowpassCoefficient (100.0f, 48000.0f), 1.0e-7f, "high-pass coefficient deterministic");
    check (onePoleLowpassCoefficient (1000.0f, 48000.0f) > onePoleLowpassCoefficient (100.0f, 48000.0f), "high-pass cutoff increases coefficient");
    float lowpassState = 0.0f;
    for (int i = 0; i < 2000; ++i) onePoleLowpassSample (1.0f, onePoleLowpassCoefficient (100.0f, 48000.0f), lowpassState);
    check (lowpassState > 0.0f && lowpassState < 1.0f, "high-pass internal low-pass state bounded");
    check (std::isfinite (onePoleLowpassSample (std::numeric_limits<float>::infinity(), 0.5f, lowpassState)), "high-pass invalid input finite");
    float lowpassFilterState = 0.0f;
    const float lpCoeff = onePoleLowpassCoefficient (1000.0f, 48000.0f);
    for (int i = 0; i < 5000; ++i) onePoleLowpassSample (1.0f, lpCoeff, lowpassFilterState);
    check (lowpassFilterState > 0.99f && lowpassFilterState <= 1.0f, "low-pass passes DC");
    lowpassFilterState = 0.0f;
    float highFrequencyPeak = 0.0f;
    for (int i = 0; i < 4800; ++i)
    {
        const float x = std::sin (6.2831853f * 10000.0f * static_cast<float> (i) / 48000.0f);
        const float y = onePoleLowpassSample (x, lpCoeff, lowpassFilterState);
        if (i > 2400) highFrequencyPeak = std::max (highFrequencyPeak, std::abs (y));
    }
    check (highFrequencyPeak < 0.15f, "low-pass attenuates high frequency");
    check (std::isfinite (onePoleLowpassSample (std::numeric_limits<float>::infinity(), lpCoeff, lowpassFilterState)), "low-pass invalid input finite");
    const auto steepLp = makeButterworthLowPass (48000.0f, 1000.0f);
    const auto steepHp = makeButterworthHighPass (48000.0f, 1000.0f);
    BiquadState lpState, hpState; float lpHigh = 0.0f, hpLow = 0.0f;
    for (int i = 0; i < 48000; ++i)
    {
        const float lowTone = std::sin (6.2831853f * 100.0f * static_cast<float> (i) / 48000.0f);
        const float highTone = std::sin (6.2831853f * 10000.0f * static_cast<float> (i) / 48000.0f);
        const float lp = processBiquad (highTone, steepLp, lpState), hp = processBiquad (lowTone, steepHp, hpState);
        if (i > 24000) { lpHigh = std::max (lpHigh, std::abs (lp)); hpLow = std::max (hpLow, std::abs (hp)); }
        check (std::isfinite (lp) && std::isfinite (hp), "steep filters remain finite");
    }
    check (lpHigh < 0.03f, "12 dB/oct low-pass rejects high frequency");
    check (hpLow < 0.03f, "12 dB/oct high-pass rejects low frequency");
    const auto invalidSteep = makeButterworthLowPass (48000.0f, std::numeric_limits<float>::quiet_NaN());
    check (std::isfinite (invalidSteep.b0) && std::isfinite (invalidSteep.a2), "steep filter invalid cutoff falls back safely");
    const auto flatEq = makePeakingEq (48000.0f, 1000.0f, 0.707f, 0.0f);
    BiquadState flatState;
    near (processBiquad (1.0f, flatEq, flatState), 1.0f, 1.0e-5f, "EQ zero gain unity");
    const auto boostEq = makePeakingEq (48000.0f, 1000.0f, 0.707f, 12.0f);
    BiquadState boostState; float boostPeak=0.0f;
    for(int i=0;i<256;++i){const float x=std::sin(6.2831853f*1000.0f*static_cast<float>(i)/48000.0f);const float y=processBiquad(x,boostEq,boostState);if(i>100)boostPeak=std::max(boostPeak,std::abs(y));check(std::isfinite(y),"EQ boost finite");}
    check(boostPeak>1.2f,"EQ boost response");
    const auto cutEq=makePeakingEq(48000.0f,1000.0f,0.707f,-12.0f);
    BiquadState cutState;float cutPeak=0.0f;
    for(int i=0;i<256;++i){const float x=std::sin(6.2831853f*1000.0f*static_cast<float>(i)/48000.0f);const float y=processBiquad(x,cutEq,cutState);if(i>100)cutPeak=std::max(cutPeak,std::abs(y));}
    check(cutPeak<0.8f,"EQ cut response");
    check(std::isfinite(processBiquad(std::numeric_limits<float>::infinity(),flatEq,flatState)),"EQ invalid input finite");
    const auto lowBand = makePeakingEq (48000.0f, 80.0f, 0.5f, 9.0f);
    const auto highBand = makePeakingEq (48000.0f, 12000.0f, 2.5f, -9.0f);
    check (std::isfinite (lowBand.b0) && std::isfinite (lowBand.a2), "parametric EQ low frequency coefficients finite");
    check (std::isfinite (highBand.b0) && std::isfinite (highBand.a2), "parametric EQ high frequency coefficients finite");
    check (std::abs (lowBand.b0 - highBand.b0) > 1.0e-4f, "parametric EQ frequency and Q change coefficients");
    const auto clampedBand = makePeakingEq (48000.0f, 0.0f, 0.0f, 100.0f);
    check (std::isfinite (clampedBand.b0) && std::isfinite (clampedBand.a1), "parametric EQ clamps invalid control extremes");
    const auto lowShelfFlat = makeLowShelf (48000.0f, 120.0f, 1.0f, 0.0f);
    const auto highShelfFlat = makeHighShelf (48000.0f, 8000.0f, 1.0f, 0.0f);
    near (lowShelfFlat.b0, 1.0f, 1.0e-5f, "low shelf zero gain unity");
    near (highShelfFlat.b0, 1.0f, 1.0e-5f, "high shelf zero gain unity");
    const auto lowShelfBoost = makeLowShelf (48000.0f, 120.0f, 1.0f, 12.0f);
    const auto highShelfCut = makeHighShelf (48000.0f, 8000.0f, 0.7f, -12.0f);
    check (std::isfinite (lowShelfBoost.b0) && std::isfinite (lowShelfBoost.a2), "low shelf boost coefficients finite");
    check (std::isfinite (highShelfCut.b0) && std::isfinite (highShelfCut.a2), "high shelf cut coefficients finite");
    check (lowShelfBoost.b0 > 1.0f, "low shelf boost response");
    const auto shelfClamp = makeLowShelf (48000.0f, 0.0f, 0.0f, 100.0f);
    check (std::isfinite (shelfClamp.b0) && std::isfinite (shelfClamp.a2), "shelf controls clamp invalid extremes");

    // Notch filter: deep attenuation at its centre, near-unity passband, and safe extremes.
    const auto notch = makeNotchEq (48000.0f, 1000.0f, 8.0f);
    BiquadState notchCentreState, notchPassState;
    float notchCentrePeak = 0.0f, notchPassPeak = 0.0f;
    for (int i = 0; i < 48000; ++i)
    {
        const float centreInput = std::sin (6.28318530718f * 1000.0f * static_cast<float> (i) / 48000.0f);
        const float passInput = std::sin (6.28318530718f * 400.0f * static_cast<float> (i) / 48000.0f);
        const float centreOutput = processBiquad (centreInput, notch, notchCentreState);
        const float passOutput = processBiquad (passInput, notch, notchPassState);
        if (i > 24000) { notchCentrePeak = std::max (notchCentrePeak, std::abs (centreOutput)); notchPassPeak = std::max (notchPassPeak, std::abs (passOutput)); }
    }
    check (notchCentrePeak < 0.02f, "notch strongly attenuates centre frequency");
    check (notchPassPeak > 0.9f, "notch preserves distant passband");
    const auto narrowNotch = makeNotchEq (48000.0f, 1000.0f, 18.0f);
    const auto wideNotch = makeNotchEq (48000.0f, 1000.0f, 1.0f);
    check (std::abs (narrowNotch.a2 - wideNotch.a2) > 1.0e-4f, "notch Q changes bandwidth coefficients");
    const auto notchClamp = makeNotchEq (48000.0f, 0.0f, 0.0f);
    check (std::isfinite (notchClamp.b0) && std::isfinite (notchClamp.a2), "notch clamps invalid control extremes");
    // Tilt response: zero is unity; positive tilts brighter, negative darker.
    const float tc = onePoleLowpassCoefficient (1000.0f, 48000.0f);
    float sl = 0.0f, sh = 0.0f, bl = 0.0f, bh = 0.0f, dl = 0.0f, dh = 0.0f;
    for (int i = 0; i < 48000; ++i)
    {
        const float phase = 6.28318530718f * static_cast<float> (i) / 48000.0f;
        const float xl = std::sin (phase * 150.0f), xh = std::sin (phase * 8000.0f);
        const float ll = onePoleLowpassSample (xl, tc, sl), lh = onePoleLowpassSample (xh, tc, sh);
        if (i > 24000) { near (tiltEqSample (xl, ll, 0.0f), xl, 1.0e-5f, "tilt zero unity"); bl = std::max (bl, std::abs (tiltEqSample (xl, ll, 8.0f))); bh = std::max (bh, std::abs (tiltEqSample (xh, lh, 8.0f))); dl = std::max (dl, std::abs (tiltEqSample (xl, ll, -8.0f))); dh = std::max (dh, std::abs (tiltEqSample (xh, lh, -8.0f))); }
    }
    check (bh > bl, "positive tilt emphasizes highs"); check (dl > dh, "negative tilt emphasizes lows");
    check (std::isfinite (tiltEqSample (1.0f, 0.5f, 100.0f)), "tilt clamps extremes");
    // Stereo width: unity at 100%, mono fold at 0%, side expansion at 200%.
    const auto normalWidth = stereoWidenerSample (0.8f, -0.2f, 100.0f);
    near (normalWidth.left, 0.8f, 1.0e-6f, "stereo width 100% preserves left");
    near (normalWidth.right, -0.2f, 1.0e-6f, "stereo width 100% preserves right");
    const auto monoWidth = stereoWidenerSample (0.8f, -0.2f, 0.0f);
    near (monoWidth.left, 0.3f, 1.0e-6f, "zero width folds left to mono");
    near (monoWidth.right, 0.3f, 1.0e-6f, "zero width folds right to mono");
    const auto wideWidth = stereoWidenerSample (0.8f, -0.2f, 200.0f);
    near (wideWidth.left - wideWidth.right, 2.0f, 1.0e-6f, "200% doubles side difference");
    const auto badWidth = stereoWidenerSample (std::numeric_limits<float>::infinity(), 0.0f, 100.0f);
    check (badWidth.left == 0.0f && badWidth.right == 0.0f, "stereo width rejects non-finite input");
    const auto bassMonoFull = bassMonoSample (1.0f, -1.0f, 0.6f, -0.6f, 100.0f);
    near (bassMonoFull.left, 0.4f, 1.0e-6f, "bass mono cancels low side in left");
    near (bassMonoFull.right, -0.4f, 1.0e-6f, "bass mono cancels low side in right");
    const auto bassMonoOff = bassMonoSample (1.0f, -1.0f, 0.6f, -0.6f, 0.0f);
    near (bassMonoOff.left, 1.0f, 1.0e-6f, "bass mono zero amount preserves left");
    near (bassMonoOff.right, -1.0f, 1.0e-6f, "bass mono zero amount preserves right");
    const auto bassMonoMid = bassMonoSample (0.8f, 0.2f, 0.4f, 0.2f, 100.0f);
    near (bassMonoMid.left, 0.7f, 1.0e-6f, "bass mono removes low-band side from left");
    near (bassMonoMid.right, 0.3f, 1.0e-6f, "bass mono removes low-band side from right");
    const auto bassMonoClamp = bassMonoSample (1.0f, -1.0f, 0.5f, -0.5f, 200.0f);
    near (bassMonoClamp.left, 0.5f, 1.0e-6f, "bass mono amount clamps");
    const auto bassMonoBad = bassMonoSample (std::numeric_limits<float>::infinity(), 0.0f, 0.0f, 0.0f, 100.0f);
    check (bassMonoBad.left == 0.0f && bassMonoBad.right == 0.0f, "bass mono rejects non-finite audio");
    near (deEsserGain (0.0f, -24.0f, 10.0f), 1.0f, 1.0e-6f, "de-esser silence remains unity");
    check (deEsserGain (0.8f, -30.0f, 12.0f) < 1.0f, "de-esser reduces above-threshold sibilance");
    near (deEsserGain (0.8f, 0.0f, 12.0f), 1.0f, 1.0e-6f, "de-esser stays unity below threshold");
    check (deEsserGain (1.0f, -60.0f, 100.0f) >= 0.1258f, "de-esser reduction is bounded to 18 dB");
    check (deEsserGain (std::numeric_limits<float>::infinity(), -24.0f, 8.0f) == 1.0f, "de-esser rejects non-finite detector");
    near (ringModulatorSample (0.75f, 1.0f), 0.75f, 1.0e-7f, "ring modulator positive carrier");
    near (ringModulatorSample (0.75f, -1.0f), -0.75f, 1.0e-7f, "ring modulator negative carrier");
    near (ringModulatorSample (0.75f, 0.0f), 0.0f, 1.0e-7f, "ring modulator zero crossing");
    check (ringModulatorSample (std::numeric_limits<float>::infinity(), 1.0f) == 0.0f, "ring modulator rejects non-finite input");
    near (bitcrusherQuantize (0.0f, 12.0f), 0.0f, 1.0e-7f, "bitcrusher zero remains zero");
    near (bitcrusherQuantize (0.5f, 16.0f), 0.5f, 2.0e-5f, "bitcrusher high resolution accuracy");
    near (bitcrusherQuantize (-0.5f, 8.0f), -bitcrusherQuantize (0.5f, 8.0f), 1.0e-7f, "bitcrusher symmetry");
    near (bitcrusherQuantize (4.0f, 4.0f), 1.0f, 1.0e-7f, "bitcrusher clamps positive input");
    check (std::isfinite (bitcrusherQuantize (std::numeric_limits<float>::infinity(), 8.0f)), "bitcrusher rejects non-finite input");
    // Auto Filter modulation must be predictable and remain below the Nyquist safety bound.
    near (autoFilterCutoffHz (1000.0f, 0.0f, 0.0f, 100.0f, 0.0f, 48000.0f), 1000.0f, 1.0e-3f, "auto filter neutral cutoff");
    near (autoFilterCutoffHz (1000.0f, 1.0f, 0.0f, 100.0f, 0.0f, 48000.0f), 4000.0f, 1.0e-2f, "auto filter LFO cutoff rise");
    near (autoFilterCutoffHz (1000.0f, 0.0f, 1.0f, 0.0f, -100.0f, 48000.0f), 250.0f, 1.0e-2f, "auto filter envelope cutoff drop");
    check (autoFilterCutoffHz (12000.0f, 1.0f, 1.0f, 100.0f, 100.0f, 48000.0f) <= 18000.0f, "auto filter clamps cutoff");
    check (std::isfinite (autoFilterCutoffHz (std::numeric_limits<float>::infinity(), 0.0f, 0.0f, 50.0f, 0.0f, 48000.0f)), "auto filter rejects non-finite controls");
    
    // Auto-Pan gain curves: neutral depth, alternating stereo motion and safe bounds.
    auto pan = autoPanGains (1.57079632679f, 0.0f, 180.0f);
    near (pan.left, 1.0f, 1.0e-6f, "auto-pan zero depth left unity");
    near (pan.right, 1.0f, 1.0e-6f, "auto-pan zero depth right unity");
    pan = autoPanGains (1.57079632679f, 100.0f, 180.0f);
    near (pan.left, 0.0f, 1.0e-5f, "auto-pan full depth left attenuation");
    near (pan.right, 1.0f, 1.0e-5f, "auto-pan full depth right open");
    pan = autoPanGains (1.57079632679f, 100.0f, 0.0f);
    near (pan.left, pan.right, 1.0e-6f, "auto-pan zero stereo phase moves channels together");
    pan = autoPanGains (0.0f, 200.0f, 360.0f);
    check (pan.left >= 0.0f && pan.left <= 1.0f && pan.right >= 0.0f && pan.right <= 1.0f, "auto-pan clamps depth and phase");
    pan = autoPanGains (std::numeric_limits<float>::infinity(), 50.0f, 90.0f);
    near (pan.left, 1.0f, 1.0e-6f, "auto-pan non-finite controls fail safely");

    // Auto-Wah TPT state-variable filter: bounded, finite and frequency-responsive.
    float wah1 = 0.0f, wah2 = 0.0f, wahLow = 0.0f, wahHigh = 0.0f;
    for (int n = 0; n < 512; ++n) { const float x = std::sin (6.28318530718f * 500.0f * static_cast<float> (n) / 48000.0f); wahLow = autoWahBandpassSample (x, 500.0f, 3.0f, 48000.0f, wah1, wah2); }
    wah1 = wah2 = 0.0f;
    for (int n = 0; n < 512; ++n) { const float x = std::sin (6.28318530718f * 500.0f * static_cast<float> (n) / 48000.0f); wahHigh = autoWahBandpassSample (x, 4000.0f, 3.0f, 48000.0f, wah1, wah2); }
    check (std::isfinite (wahLow) && std::isfinite (wahHigh), "auto-wah outputs remain finite");
    check (std::abs (wahLow) > std::abs (wahHigh), "auto-wah band-pass follows its cutoff");
    wah1 = wah2 = 0.0f;
    check (std::isfinite (autoWahBandpassSample (std::numeric_limits<float>::infinity(), 700.0f, 8.0f, 48000.0f, wah1, wah2)), "auto-wah rejects non-finite audio");
    check (std::abs (autoWahBandpassSample (64.0f, 900000.0f, 100.0f, 48000.0f, wah1, wah2)) <= 64.0f, "auto-wah clamps cutoff, resonance and output");

    // Transient shaper: attack and sustain respond to opposite envelope slopes.
    near (transientShaperGainDb (0.0f, 0.0f, 100.0f, 100.0f), 0.0f, 1.0e-6f, "transient silence stays unity");
    near (transientShaperGainDb (1.0f, 0.25f, 100.0f, 0.0f), 9.0f, 1.0e-5f, "transient attack boost");
    near (transientShaperGainDb (0.25f, 1.0f, 0.0f, 100.0f), 9.0f, 1.0e-5f, "transient sustain boost");
    near (transientShaperGainDb (1.0f, 0.25f, -100.0f, 0.0f), -9.0f, 1.0e-5f, "transient attack reduction");
    near (transientShaperGainDb (1.0f, 0.0f, 1000.0f, 1000.0f), 12.0f, 1.0e-5f, "transient gain bounded");
    check (std::isfinite (transientShaperGainDb (std::numeric_limits<float>::infinity(), 0.0f, 50.0f, 50.0f)), "transient rejects non-finite envelope");
    // Tape Wow & Flutter: independent modulation depths stay bounded and finite.
    near (multibandCompressorGain (0.0f, -18.0f, 3.0f), 1.0f, 1.0e-6f, "multiband silence remains unity");
    near (multibandCompressorGain (0.1f, -18.0f, 1.0f), 1.0f, 1.0e-6f, "multiband 1:1 ratio remains unity");
    check (multibandCompressorGain (1.0f, -18.0f, 4.0f) < 1.0f, "multiband reduces above threshold");
    check (multibandCompressorGain (1.0f, -18.0f, 4.0f) >= 0.003981f, "multiband gain reduction is bounded");
    near (multibandCompressorGain (std::numeric_limits<float>::infinity(), -18.0f, 4.0f), 1.0f, 1.0e-6f, "multiband rejects non-finite detector");
    near (tapeWowFlutterDelayMs (0.0f, 0.0f, 1.0f, 2.0f), 2.0f, 1.0e-6f, "tape modulation neutral delay");
    check (tapeWowFlutterDelayMs (3.0f, 1.0f, 1.57079632679f, 1.57079632679f) <= 6.5f, "tape modulation positive bound");
    near (tapeWowFlutterDelayMs (3.0f, 1.0f, -1.57079632679f, -1.57079632679f), 0.5f, 1.0e-5f, "tape modulation negative bound");
    near (tapeWowFlutterDelayMs (std::numeric_limits<float>::infinity(), 0.2f, 0.0f, 0.0f), 2.0f, 1.0e-6f, "tape modulation non-finite fallback");
    near (rotarySpeakerGain (0.7f, 0.0f, false), 1.0f, 1.0e-6f, "rotary speaker zero depth is transparent");
    const float rotaryLeft = rotarySpeakerGain (1.2f, 1.0f, false);
    const float rotaryRight = rotarySpeakerGain (1.2f, 1.0f, true);
    check (std::isfinite (rotaryLeft) && std::isfinite (rotaryRight), "rotary speaker gains remain finite");
    check (rotaryLeft >= 0.0f && rotaryLeft <= 1.5f && rotaryRight >= 0.0f && rotaryRight <= 1.5f, "rotary speaker gains are bounded");
    check (std::abs (rotaryLeft - rotaryRight) > 0.01f, "rotary speaker creates stereo rotor movement");
    near (rotarySpeakerGain (std::numeric_limits<float>::infinity(), 0.5f, false), 1.0f, 1.0e-6f, "rotary speaker non-finite phase fallback");

    if (failures == 0) std::cout << "All GBDV2 DSP math tests passed.\\n";
    return failures == 0 ? 0 : 1;
}
