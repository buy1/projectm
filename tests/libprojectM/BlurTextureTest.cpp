#include <gtest/gtest.h>

#include <MilkdropPreset/BlurTexture.hpp>
#include <MilkdropPreset/PerFrameContext.hpp>

#include <projectm-eval.h>

#include <memory>

using libprojectM::MilkdropPreset::BlurTexture;
using libprojectM::MilkdropPreset::PerFrameContext;

namespace {

/**
 * PresetState needs an OpenGL context, so the expression context is set up with its own memory here.
 */
class BlurTextureTest : public testing::Test
{
protected:
    void SetUp() override
    {
        memory = projectm_eval_memory_buffer_create();
        context = std::make_unique<PerFrameContext>(memory, &registers);
        context->RegisterBuiltinVariables();
    }

    void TearDown() override
    {
        context.reset();
        projectm_eval_memory_buffer_destroy(memory);
    }

    void SetBlurValues(double min1, double max1, double min2, double max2, double min3, double max3)
    {
        *context->blur1_min = min1;
        *context->blur1_max = max1;
        *context->blur2_min = min2;
        *context->blur2_max = max2;
        *context->blur3_min = min3;
        *context->blur3_max = max3;
    }

    projectm_eval_mem_buffer memory{};
    PRJM_EVAL_F registers[100]{};
    std::unique_ptr<PerFrameContext> context;
};

} // namespace

TEST_F(BlurTextureTest, WideRangesAreKept)
{
    SetBlurValues(0.0, 1.0, 0.1, 0.9, 0.2, 0.8);

    BlurTexture::Values blurMin{};
    BlurTexture::Values blurMax{};
    BlurTexture::GetSafeBlurMinMaxValues(*context, blurMin, blurMax);

    EXPECT_FLOAT_EQ(blurMin[0], 0.0f);
    EXPECT_FLOAT_EQ(blurMax[0], 1.0f);
    EXPECT_FLOAT_EQ(blurMin[1], 0.1f);
    EXPECT_FLOAT_EQ(blurMax[1], 0.9f);
    EXPECT_FLOAT_EQ(blurMin[2], 0.2f);
    EXPECT_FLOAT_EQ(blurMax[2], 0.8f);
}

TEST_F(BlurTextureTest, EqualMinMaxArePushedApartAroundAverage)
{
    // Equal min and max values would divide by zero in the blur shaders.
    SetBlurValues(0.5, 0.5, 0.5, 0.5, 0.5, 0.5);

    BlurTexture::Values blurMin{};
    BlurTexture::Values blurMax{};
    BlurTexture::GetSafeBlurMinMaxValues(*context, blurMin, blurMax);

    for (size_t level = 0; level < 3; level++)
    {
        EXPECT_FLOAT_EQ(blurMin[level], 0.45f) << "Blur level " << level + 1;
        EXPECT_FLOAT_EQ(blurMax[level], 0.55f) << "Blur level " << level + 1;
        EXPECT_GT(blurMax[level] - blurMin[level], 0.0f) << "Blur level " << level + 1;
    }
}

TEST_F(BlurTextureTest, CloseMinMaxArePushedApartToMinimumDistance)
{
    SetBlurValues(0.2, 0.22, 0.0, 1.0, 0.0, 1.0);

    BlurTexture::Values blurMin{};
    BlurTexture::Values blurMax{};
    BlurTexture::GetSafeBlurMinMaxValues(*context, blurMin, blurMax);

    EXPECT_FLOAT_EQ(blurMin[0], 0.16f);
    EXPECT_FLOAT_EQ(blurMax[0], 0.26f);
    EXPECT_NEAR(blurMax[0] - blurMin[0], 0.1f, 1e-6f);

    // Later levels can't have a wider range than the previous ones.
    for (size_t level = 1; level < 3; level++)
    {
        EXPECT_GE(blurMin[level], blurMin[level - 1]) << "Blur level " << level + 1;
        EXPECT_LE(blurMax[level], blurMax[level - 1]) << "Blur level " << level + 1;
        EXPECT_GT(blurMax[level] - blurMin[level], 0.0f) << "Blur level " << level + 1;
    }
}

TEST_F(BlurTextureTest, InvertedMinMaxStayOrdered)
{
    SetBlurValues(0.8, 0.2, 0.0, 1.0, 0.0, 1.0);

    BlurTexture::Values blurMin{};
    BlurTexture::Values blurMax{};
    BlurTexture::GetSafeBlurMinMaxValues(*context, blurMin, blurMax);

    for (size_t level = 0; level < 3; level++)
    {
        EXPECT_GT(blurMax[level] - blurMin[level], 0.0f) << "Blur level " << level + 1;
    }
}
