#include <gtest/gtest.h>

#include <MilkdropPreset/VideoEcho.hpp>
#include <MilkdropPreset/WaveformMode.hpp>

#include <limits>

using libprojectM::MilkdropPreset::VideoEcho;
using libprojectM::MilkdropPreset::WaveformMode;
using libprojectM::MilkdropPreset::WaveformModeFromValue;

TEST(WaveformModeFromValue, ValidModesAreKept)
{
    for (int mode = 0; mode < static_cast<int>(WaveformMode::Count); mode++)
    {
        EXPECT_EQ(WaveformModeFromValue(static_cast<double>(mode)), static_cast<WaveformMode>(mode));
    }
}

TEST(WaveformModeFromValue, FractionalValuesAreTruncated)
{
    EXPECT_EQ(WaveformModeFromValue(6.9), WaveformMode::Line);
    EXPECT_EQ(WaveformModeFromValue(0.5), WaveformMode::Circle);
}

TEST(WaveformModeFromValue, LargeValuesWrapAround)
{
    constexpr int count = static_cast<int>(WaveformMode::Count);

    EXPECT_EQ(WaveformModeFromValue(count), WaveformMode::Circle);
    EXPECT_EQ(WaveformModeFromValue(count + 2), WaveformMode::CenteredSpiro);
    EXPECT_LT(static_cast<int>(WaveformModeFromValue(1e12)), count);
    EXPECT_GE(static_cast<int>(WaveformModeFromValue(1e12)), 0);
}

TEST(WaveformModeFromValue, NegativeValuesWrapIntoValidRange)
{
    EXPECT_EQ(WaveformModeFromValue(-1.0), WaveformMode::Milkdrop2077WaveLasso);
    EXPECT_GE(static_cast<int>(WaveformModeFromValue(-1e12)), 0);
    EXPECT_LT(static_cast<int>(WaveformModeFromValue(-1e12)), static_cast<int>(WaveformMode::Count));
}

TEST(WaveformModeFromValue, NonFiniteValuesSelectFirstMode)
{
    EXPECT_EQ(WaveformModeFromValue(std::numeric_limits<double>::quiet_NaN()), WaveformMode::Circle);
    EXPECT_EQ(WaveformModeFromValue(std::numeric_limits<double>::infinity()), WaveformMode::Circle);
    EXPECT_EQ(WaveformModeFromValue(-std::numeric_limits<double>::infinity()), WaveformMode::Circle);
}

TEST(EchoOrientationFromValue, ValidOrientationsAreKept)
{
    for (int orientation = 0; orientation < 4; orientation++)
    {
        EXPECT_EQ(VideoEcho::EchoOrientationFromValue(orientation), orientation);
    }
}

TEST(EchoOrientationFromValue, OutOfRangeValuesWrapIntoValidRange)
{
    EXPECT_EQ(VideoEcho::EchoOrientationFromValue(5.0), 1);
    EXPECT_EQ(VideoEcho::EchoOrientationFromValue(3.7), 3);
    EXPECT_EQ(VideoEcho::EchoOrientationFromValue(-1.0), 3);
    EXPECT_EQ(VideoEcho::EchoOrientationFromValue(std::numeric_limits<double>::quiet_NaN()), 0);
    EXPECT_EQ(VideoEcho::EchoOrientationFromValue(std::numeric_limits<double>::infinity()), 0);
}
