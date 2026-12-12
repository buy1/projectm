#pragma once

#include "PerFrameContext.hpp"
#include "PresetState.hpp"

#include <Renderer/Mesh.hpp>

namespace libprojectM {
namespace MilkdropPreset {

/**
 * @brief Renders a video "echo" (ghost image) effect and gamma adjustments.
 */
class VideoEcho
{
public:
	VideoEcho() = delete;
    explicit VideoEcho(const PresetState& presetState);

    /**
     * @brief Draws the video echo or gamma adjustment effect.
     * @param perFrameContext The per-frame context holding the current frame's echo and gamma values.
     */
    void Draw(const PerFrameContext& perFrameContext);

    /**
     * @brief Converts a (per-frame evaluated) echo orientation value into the range 0..3.
     * @param value The echo orientation value, e.g. from the "echo_orient" per-frame variable.
     * @return The echo orientation, 0 = normal, 1 = flip on x, 2 = flip on y, 3 = flip on both.
     */
    static auto EchoOrientationFromValue(double value) -> int;

private:
    void DrawVideoEcho(float videoEchoZoom, float videoEchoAlpha, int videoEchoOrientation, float gammaAdj);

    void DrawGammaAdjustment(float gammaAdj);

    const PresetState& m_presetState; //!< The global preset state.

    std::array<std::array<float, 3>, 4> m_shade; // !< Random, changing color values for the four corners
    Renderer::Mesh m_echoMesh; //!< The video echo/gamma adj mesh
    Renderer::Sampler m_sampler{GL_CLAMP_TO_EDGE, GL_LINEAR};
};

} // namespace MilkdropPreset
} // namespace libprojectM
