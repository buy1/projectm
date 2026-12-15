#include <gtest/gtest.h>

#include <Renderer/RenderContext.hpp>

using libprojectM::Renderer::RenderContext;

TEST(AspectCorrection, EnabledCorrectsLandscapeViewport)
{
    RenderContext context;
    context.SetAspectRatio(1600, 900, true);

    EXPECT_FLOAT_EQ(context.aspectX, 1.0f);
    EXPECT_FLOAT_EQ(context.aspectY, 900.0f / 1600.0f);
    EXPECT_FLOAT_EQ(context.invAspectX, 1.0f);
    EXPECT_FLOAT_EQ(context.invAspectY, 1600.0f / 900.0f);
}

TEST(AspectCorrection, EnabledCorrectsPortraitViewport)
{
    RenderContext context;
    context.SetAspectRatio(600, 800, true);

    EXPECT_FLOAT_EQ(context.aspectX, 600.0f / 800.0f);
    EXPECT_FLOAT_EQ(context.aspectY, 1.0f);
    EXPECT_FLOAT_EQ(context.invAspectX, 800.0f / 600.0f);
    EXPECT_FLOAT_EQ(context.invAspectY, 1.0f);
}

TEST(AspectCorrection, EnabledLeavesSquareViewportUnchanged)
{
    RenderContext context;
    context.SetAspectRatio(512, 512, true);

    EXPECT_FLOAT_EQ(context.aspectX, 1.0f);
    EXPECT_FLOAT_EQ(context.aspectY, 1.0f);
    EXPECT_FLOAT_EQ(context.invAspectX, 1.0f);
    EXPECT_FLOAT_EQ(context.invAspectY, 1.0f);
}

TEST(AspectCorrection, DisabledUsesNeutralAspectValues)
{
    for (auto size : {std::make_pair(1600, 900), std::make_pair(600, 800), std::make_pair(512, 512)})
    {
        RenderContext context;
        context.SetAspectRatio(size.first, size.second, false);

        EXPECT_FLOAT_EQ(context.aspectX, 1.0f);
        EXPECT_FLOAT_EQ(context.aspectY, 1.0f);
        EXPECT_FLOAT_EQ(context.invAspectX, 1.0f);
        EXPECT_FLOAT_EQ(context.invAspectY, 1.0f);
    }
}

TEST(AspectCorrection, TogglingRestoresCorrectedValues)
{
    RenderContext context;
    context.SetAspectRatio(1600, 900, false);
    context.SetAspectRatio(1600, 900, true);

    EXPECT_FLOAT_EQ(context.aspectY, 900.0f / 1600.0f);
    EXPECT_FLOAT_EQ(context.invAspectY, 1600.0f / 900.0f);
}

TEST(AspectCorrection, EmptyViewportStaysFinite)
{
    RenderContext context;
    context.SetAspectRatio(0, 0, true);
    EXPECT_FLOAT_EQ(context.aspectX, 1.0f);
    EXPECT_FLOAT_EQ(context.aspectY, 1.0f);

    context.SetAspectRatio(800, 0, true);
    EXPECT_FLOAT_EQ(context.aspectX, 1.0f);
    EXPECT_FLOAT_EQ(context.aspectY, 1.0f);
    EXPECT_FLOAT_EQ(context.invAspectX, 1.0f);
    EXPECT_FLOAT_EQ(context.invAspectY, 1.0f);
}
