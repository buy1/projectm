#include "Filters.hpp"

#include <Renderer/BlendMode.hpp>

using libprojectM::Renderer::BlendMode;

namespace libprojectM {
namespace MilkdropPreset {

Filters::Filters(const PresetState& presetState)
    : m_presetState(presetState)
    , m_filterMesh(Renderer::VertexBufferUsage::StaticDraw)
{
    m_filterMesh.SetRenderPrimitiveType(Renderer::Mesh::PrimitiveType::TriangleStrip);
    m_filterMesh.SetVertexCount(4);
}

void Filters::Draw(const PerFrameContext& perFrameContext)
{
    // Read the flags after per-frame code was evaluated, as presets can toggle these on every frame.
    bool const brighten = *perFrameContext.brighten > 0;
    bool const darken = *perFrameContext.darken > 0;
    bool const solarize = *perFrameContext.solarize > 0;
    bool const invert = *perFrameContext.invert > 0;

    if (!brighten && !darken && !solarize && !invert)
    {
        return;
    }

    UpdateMesh();

    if (m_viewportWidth == 0 || m_viewportHeight == 0)
    {
        return;
    }

    BlendMode::SetBlendActive(true);

    auto shader = m_presetState.untexturedShader.lock();
    shader->Bind();
    shader->SetUniformMat4x4("vertex_transformation", PresetState::orthogonalProjection);
    shader->SetUniformFloat("vertex_point_size", 1.0f);

    glVertexAttrib4f(1, 1.0, 1.0, 1.0, 1.0);

    if (brighten)
    {
        Brighten();
    }
    if (darken)
    {
        Darken();
    }
    if (solarize)
    {
        Solarize();
    }
    if (invert)
    {
        Invert();
    }

    Renderer::Mesh::Unbind();
    Renderer::Shader::Unbind();

    BlendMode::SetBlendActive(false);
}


void Filters::Brighten()
{
    BlendMode::SetBlendFunction(BlendMode::Function::OneMinusDestinationColor, BlendMode::Function::Zero);
    m_filterMesh.Draw();
    BlendMode::SetBlendFunction(BlendMode::Function::Zero, BlendMode::Function::DestinationColor);
    m_filterMesh.Draw();
    BlendMode::SetBlendFunction(BlendMode::Function::OneMinusDestinationColor, BlendMode::Function::Zero);
    m_filterMesh.Draw();
}

void Filters::Darken()
{
    BlendMode::SetBlendFunction(BlendMode::Function::Zero, BlendMode::Function::DestinationColor);
    m_filterMesh.Draw();
}

void Filters::Solarize()
{
    BlendMode::SetBlendFunction(BlendMode::Function::Zero, BlendMode::Function::OneMinusDestinationColor);
    m_filterMesh.Draw();
    BlendMode::SetBlendFunction(BlendMode::Function::DestinationColor, BlendMode::Function::One);
    m_filterMesh.Draw();
}

void Filters::Invert()
{
    BlendMode::SetBlendFunction(BlendMode::Function::OneMinusDestinationColor, BlendMode::Function::Zero);
    m_filterMesh.Draw();
}

void Filters::UpdateMesh()
{
    if (m_viewportWidth == m_presetState.renderContext.viewportSizeX &&
        m_viewportHeight == m_presetState.renderContext.viewportSizeY)
    {
        return;
    }

    m_viewportWidth = m_presetState.renderContext.viewportSizeX;
    m_viewportHeight = m_presetState.renderContext.viewportSizeY;

    float const fOnePlusInvWidth = 1.0f + 1.0f / static_cast<float>(m_viewportWidth);
    float const fOnePlusInvHeight = 1.0f + 1.0f / static_cast<float>(m_viewportHeight);
    m_filterMesh.Vertices().Set({{-fOnePlusInvWidth, fOnePlusInvHeight},
                                 {fOnePlusInvWidth, fOnePlusInvHeight},
                                 {-fOnePlusInvWidth, -fOnePlusInvHeight},
                                 {fOnePlusInvWidth, -fOnePlusInvHeight}});

    m_filterMesh.Update();
}

} // namespace MilkdropPreset
} // namespace libprojectM
