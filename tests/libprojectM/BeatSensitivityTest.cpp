#include <gtest/gtest.h>

#include <Audio/AudioConstants.hpp>
#include <Audio/PCM.hpp>

#include <array>
#include <cmath>
#include <limits>

using libprojectM::Audio::FrameAudioData;
using libprojectM::Audio::PCM;

namespace {

constexpr double SecondsPerFrame{1.0 / 60.0};

/**
 * Feeds the PCM instance with a sine wave and updates the frame audio data, like projectM does once per frame.
 */
void RenderAudioFrames(PCM& pcm, uint32_t& frame, int frameCount, float amplitude)
{
    std::array<float, 2 * libprojectM::Audio::AudioBufferSamples> samples{};

    for (int i = 0; i < frameCount; i++)
    {
        for (size_t sample = 0; sample < samples.size() / 2; sample++)
        {
            // Low frequency, so the signal ends up in the bass band.
            float const value = amplitude * std::sin(static_cast<float>(sample) * 0.05f);
            samples[sample * 2] = value;
            samples[sample * 2 + 1] = value;
        }

        pcm.Add(samples.data(), 2, samples.size() / 2);
        pcm.UpdateFrameAudioData(SecondsPerFrame, frame++);
    }
}

void ExpectFinite(const FrameAudioData& data)
{
    for (float value : {data.bass, data.bassAtt, data.mid, data.midAtt, data.treb, data.trebAtt, data.vol, data.volAtt})
    {
        EXPECT_TRUE(std::isfinite(value));
    }
}

void ExpectScaled(const FrameAudioData& reference, const FrameAudioData& scaled, float factor)
{
    EXPECT_FLOAT_EQ(scaled.bass, reference.bass * factor);
    EXPECT_FLOAT_EQ(scaled.bassAtt, reference.bassAtt * factor);
    EXPECT_FLOAT_EQ(scaled.mid, reference.mid * factor);
    EXPECT_FLOAT_EQ(scaled.midAtt, reference.midAtt * factor);
    EXPECT_FLOAT_EQ(scaled.treb, reference.treb * factor);
    EXPECT_FLOAT_EQ(scaled.trebAtt, reference.trebAtt * factor);
    EXPECT_FLOAT_EQ(scaled.vol, reference.vol * factor);
    EXPECT_FLOAT_EQ(scaled.volAtt, reference.volAtt * factor);
}

/**
 * Plays quiet audio for a while, then a loud beat, so the beat detection values are well above 1.0.
 */
class BeatSensitivityTest : public testing::Test
{
protected:
    void SetUp() override
    {
        RenderAudioFrames(pcm, frame, 100, 0.05f);
        RenderAudioFrames(pcm, frame, 1, 0.8f);
    }

    PCM pcm;
    uint32_t frame{0};
};

} // namespace

TEST_F(BeatSensitivityTest, DefaultIsOne)
{
    PCM freshPcm;
    EXPECT_FLOAT_EQ(freshPcm.GetBeatSensitivity(), 1.0f);
}

TEST_F(BeatSensitivityTest, DefaultPassesBeatValuesThrough)
{
    auto const data = pcm.GetFrameAudioData();

    // The loud frame after quiet ones must register as a beat.
    EXPECT_GT(data.bass, 1.5f);
    EXPECT_GT(data.vol, 1.0f);
    ExpectFinite(data);

    pcm.SetBeatSensitivity(1.0f);
    ExpectScaled(data, pcm.GetFrameAudioData(), 1.0f);
}

TEST_F(BeatSensitivityTest, ReducedSensitivityLowersBeatValues)
{
    auto const reference = pcm.GetFrameAudioData();

    pcm.SetBeatSensitivity(0.5f);
    EXPECT_FLOAT_EQ(pcm.GetBeatSensitivity(), 0.5f);

    auto const data = pcm.GetFrameAudioData();
    ExpectScaled(reference, data, 0.5f);
    EXPECT_LT(data.bass, reference.bass);
    ExpectFinite(data);
}

TEST_F(BeatSensitivityTest, BoostedSensitivityRaisesBeatValues)
{
    auto const reference = pcm.GetFrameAudioData();

    pcm.SetBeatSensitivity(2.0f);
    EXPECT_FLOAT_EQ(pcm.GetBeatSensitivity(), 2.0f);

    auto const data = pcm.GetFrameAudioData();
    ExpectScaled(reference, data, 2.0f);
    EXPECT_GT(data.bass, reference.bass);
    ExpectFinite(data);
}

TEST_F(BeatSensitivityTest, ZeroSensitivityRemovesAnyReaction)
{
    pcm.SetBeatSensitivity(0.0f);
    EXPECT_FLOAT_EQ(pcm.GetBeatSensitivity(), 0.0f);

    auto data = pcm.GetFrameAudioData();
    ExpectFinite(data);
    for (float value : {data.bass, data.bassAtt, data.mid, data.midAtt, data.treb, data.trebAtt, data.vol, data.volAtt})
    {
        EXPECT_FLOAT_EQ(value, 0.0f);
    }

    // Further frames, including loud ones, still produce no reaction and no NaN/Inf.
    RenderAudioFrames(pcm, frame, 10, 1.0f);
    data = pcm.GetFrameAudioData();
    ExpectFinite(data);
    EXPECT_FLOAT_EQ(data.bass, 0.0f);
    EXPECT_FLOAT_EQ(data.vol, 0.0f);
}

TEST_F(BeatSensitivityTest, DoesNotChangeWaveformOrSpectrum)
{
    auto const reference = pcm.GetFrameAudioData();

    pcm.SetBeatSensitivity(2.0f);
    auto const data = pcm.GetFrameAudioData();

    EXPECT_EQ(data.waveformLeft, reference.waveformLeft);
    EXPECT_EQ(data.waveformRight, reference.waveformRight);
    EXPECT_EQ(data.spectrumLeft, reference.spectrumLeft);
    EXPECT_EQ(data.spectrumRight, reference.spectrumRight);
}

TEST_F(BeatSensitivityTest, ChangingSensitivityDoesNotAffectBeatDetectionState)
{
    auto const reference = pcm.GetFrameAudioData();

    // Changing the sensitivity only scales the output, so switching back restores the exact values.
    pcm.SetBeatSensitivity(0.0f);
    pcm.SetBeatSensitivity(1.0f);
    ExpectScaled(reference, pcm.GetFrameAudioData(), 1.0f);
}

TEST(BeatSensitivity, ValuesAreClampedToValidRange)
{
    PCM pcm;

    pcm.SetBeatSensitivity(5.0f);
    EXPECT_FLOAT_EQ(pcm.GetBeatSensitivity(), 2.0f);

    pcm.SetBeatSensitivity(-1.0f);
    EXPECT_FLOAT_EQ(pcm.GetBeatSensitivity(), 0.0f);

    pcm.SetBeatSensitivity(std::numeric_limits<float>::infinity());
    EXPECT_FLOAT_EQ(pcm.GetBeatSensitivity(), 2.0f);

    pcm.SetBeatSensitivity(-std::numeric_limits<float>::infinity());
    EXPECT_FLOAT_EQ(pcm.GetBeatSensitivity(), 0.0f);
}

TEST(BeatSensitivity, NaNIsIgnored)
{
    PCM pcm;

    pcm.SetBeatSensitivity(0.75f);
    pcm.SetBeatSensitivity(std::numeric_limits<float>::quiet_NaN());
    EXPECT_FLOAT_EQ(pcm.GetBeatSensitivity(), 0.75f);
}

TEST(BeatSensitivity, SilenceStaysFiniteAtAllSensitivities)
{
    PCM pcm;
    uint32_t frame{0};
    RenderAudioFrames(pcm, frame, 60, 0.0f);

    for (float sensitivity : {0.0f, 0.5f, 1.0f, 2.0f})
    {
        pcm.SetBeatSensitivity(sensitivity);
        auto const data = pcm.GetFrameAudioData();
        ExpectFinite(data);

        // Silence reports neutral values (1.0), scaled by the sensitivity.
        EXPECT_FLOAT_EQ(data.bass, sensitivity);
        EXPECT_FLOAT_EQ(data.mid, sensitivity);
        EXPECT_FLOAT_EQ(data.treb, sensitivity);
    }
}
