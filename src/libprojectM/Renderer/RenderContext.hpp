/**
* @file RenderContext.hpp
* @brief A class holding per-frame render values for use in preset rendering.
*/
#pragma once

#include <projectM-4/projectM_cxx_export.h>

namespace libprojectM {
namespace Renderer {

class ShaderCache;
class TextureManager;

/**
 * @brief Holds all global data of the current rendering context, which can change from frame to frame.
 */
class PROJECTM_CXX_EXPORT RenderContext
{
public:
    /**
     * @brief Calculates the aspect ratio values for the given viewport size.
     *
     * With aspect correction enabled, the shorter viewport axis gets an aspect value of
     * shorter/longer size, so presets keep their shapes in non-square viewports. With aspect
     * correction disabled, all aspect values are 1.0 and presets are stretched to fill the viewport.
     *
     * @param width The viewport width in pixels.
     * @param height The viewport height in pixels.
     * @param aspectCorrection Whether aspect correction is enabled.
     */
    void SetAspectRatio(int width, int height, bool aspectCorrection)
    {
        aspectX = 1.0f;
        aspectY = 1.0f;

        if (aspectCorrection && width > 0 && height > 0)
        {
            if (height > width)
            {
                aspectX = static_cast<float>(width) / static_cast<float>(height);
            }
            else if (width > height)
            {
                aspectY = static_cast<float>(height) / static_cast<float>(width);
            }
        }

        invAspectX = 1.0f / aspectX;
        invAspectY = 1.0f / aspectY;
    }

    float time{0.0f};          //!< Time since the preset started, in seconds.
    int frame{0};              //!< Frames rendered so far.
    float fps{0.0f};           //!< Frames per second.
    float progress{0.0f};      //!< Preset progress.
    float blendProgress{0.0f}; //!< Preset transition/blending progress.
    int viewportSizeX{0};      //!< Horizontal viewport size in pixels
    int viewportSizeY{0};      //!< Vertical viewport size in pixels
    float aspectX{1.0};        //!< X aspect ratio.
    float aspectY{1.0};        //!< Y aspect ratio.
    float invAspectX{1.0};     //!< Inverse X aspect ratio.
    float invAspectY{1.0};     //!< Inverse Y aspect ratio.

    int perPixelMeshX{64}; //!< Per-pixel/per-vertex mesh X resolution.
    int perPixelMeshY{48}; //!< Per-pixel/per-vertex mesh Y resolution.

    float texelOffsetX{0.0f}; //!< Horizontal texel offset in the warp shader.
    float texelOffsetY{0.0f}; //!< Vertical texel offset in the warp shader.

    int targetColorBits{8}; //!< Bits per color channel of the framebuffer the frame is drawn to.

    TextureManager* textureManager{nullptr}; //!< Holds all loaded textures for shader access.
    ShaderCache* shaderCache{nullptr}; //!< The shader chace of this projectM instance.
};

} // namespace Renderer
} // namespace libprojectM
