#include "CustomShape.hpp"

#include "PresetFileParser.hpp"

#include <Renderer/BlendMode.hpp>
#include <Renderer/TextureManager.hpp>

#include <vector>

namespace libprojectM {
namespace MilkdropPreset {

CustomShape::CustomShape(PresetState& presetState)
    : m_outlineMesh(Renderer::VertexBufferUsage::StreamDraw, true, false)
    , m_fillMesh(Renderer::VertexBufferUsage::StreamDraw, true, false)
    , m_presetState(presetState)
    , m_perFrameContext(presetState.globalMemory, &presetState.globalRegisters)
{
    m_outlineMesh.SetRenderPrimitiveType(Renderer::Mesh::PrimitiveType::Lines);
    m_fillMesh.SetRenderPrimitiveType(Renderer::Mesh::PrimitiveType::Triangles);

    m_perFrameContext.RegisterBuiltinVariables();
}

void CustomShape::Initialize(PresetFileParser& parsedFile, int index)
{
    std::string const shapecodePrefix = "shapecode_" + std::to_string(index) + "_";

    m_index = index;
    m_enabled = parsedFile.GetBool(shapecodePrefix + "enabled", m_enabled);
    m_sides = parsedFile.GetInt(shapecodePrefix + "sides", m_sides);
    m_additive = parsedFile.GetBool(shapecodePrefix + "additive", m_additive);
    m_thickOutline = parsedFile.GetBool(shapecodePrefix + "thickOutline", m_thickOutline);
    m_textured = parsedFile.GetBool(shapecodePrefix + "textured", m_textured);
    m_instances = parsedFile.GetInt(shapecodePrefix + "num_inst", m_instances);
    m_x = parsedFile.GetFloat(shapecodePrefix + "x", m_x);
    m_y = parsedFile.GetFloat(shapecodePrefix + "y", m_y);
    m_radius = parsedFile.GetFloat(shapecodePrefix + "rad", m_radius);
    m_angle = parsedFile.GetFloat(shapecodePrefix + "ang", m_angle);
    m_tex_ang = parsedFile.GetFloat(shapecodePrefix + "tex_ang", m_tex_ang);
    m_tex_zoom = parsedFile.GetFloat(shapecodePrefix + "tex_zoom", m_tex_zoom);
    m_r = parsedFile.GetFloat(shapecodePrefix + "r", m_r);
    m_g = parsedFile.GetFloat(shapecodePrefix + "g", m_g);
    m_b = parsedFile.GetFloat(shapecodePrefix + "b", m_b);
    m_a = parsedFile.GetFloat(shapecodePrefix + "a", m_a);
    m_r2 = parsedFile.GetFloat(shapecodePrefix + "r2", m_r2);
    m_g2 = parsedFile.GetFloat(shapecodePrefix + "g2", m_g2);
    m_b2 = parsedFile.GetFloat(shapecodePrefix + "b2", m_b2);
    m_a2 = parsedFile.GetFloat(shapecodePrefix + "a2", m_a2);
    m_border_r = parsedFile.GetFloat(shapecodePrefix + "border_r", m_border_r);
    m_border_g = parsedFile.GetFloat(shapecodePrefix + "border_g", m_border_g);
    m_border_b = parsedFile.GetFloat(shapecodePrefix + "border_b", m_border_b);
    m_border_a = parsedFile.GetFloat(shapecodePrefix + "border_a", m_border_a);

    // projectM addition: texture name to use for rendering the shape
    m_image = parsedFile.GetString(shapecodePrefix + "image", "");
}

void CustomShape::CompileCodeAndRunInitExpressions()
{
    m_perFrameContext.LoadStateVariables(m_presetState, *this, 0);
    m_perFrameContext.EvaluateInitCode(m_presetState.customShapeInitCode[m_index], *this);

    for (int t = 0; t < TVarCount; t++)
    {
        m_tValuesAfterInitCode[t] = *m_perFrameContext.t_vars[t];
    }

    m_perFrameContext.CompilePerFrameCode(m_presetState.customShapePerFrameCode[m_index], *this);
}

void CustomShape::Draw()
{
    static constexpr float pi = 3.141592653589793f;

    if (!m_enabled || m_instances <= 0)
    {
        return;
    }

    auto untexturedShader = m_presetState.untexturedShader.lock();
    auto texturedShader = m_presetState.texturedShader.lock();

    Renderer::TextureSamplerDescriptor customTextureDesc;
    bool hasCustomTexture{false};
    if (!m_image.empty())
    {
        customTextureDesc = m_presetState.renderContext.textureManager->GetTexture(m_image);
        hasCustomTexture = !customTextureDesc.Empty();
    }

    const float textureAspectY = hasCustomTexture ? 1.0f : m_presetState.renderContext.aspectY;
    const float incrementX = 1.0f / static_cast<float>(m_presetState.renderContext.viewportSizeX);
    const float incrementY = 1.0f / static_cast<float>(m_presetState.renderContext.viewportSizeY);
    const int outlineIterations = m_thickOutline ? 4 : 1;
    const float outlineOffsetsX[4] = {0.0f, incrementX, incrementX, 0.0f};
    const float outlineOffsetsY[4] = {0.0f, 0.0f, incrementY, incrementY};

    auto& fillVerts = m_fillMesh.Vertices().Get();
    auto& fillColors = m_fillMesh.Colors().Get();
    auto& fillUVs = m_fillMesh.UVs().Get();
    auto& fillIndices = m_fillMesh.Indices().Get();

    auto& lineVerts = m_outlineMesh.Vertices().Get();
    auto& lineColors = m_outlineMesh.Colors().Get();
    auto& lineIndices = m_outlineMesh.Indices().Get();

    fillVerts.clear();
    fillColors.clear();
    fillUVs.clear();
    fillIndices.clear();
    lineVerts.clear();
    lineColors.clear();
    lineIndices.clear();

    Renderer::BlendMode::SetBlendActive(true);

    auto flushFills = [&](bool additive, bool textured) {
        if (fillIndices.empty())
        {
            return;
        }

        Renderer::BlendMode::SetBlendFunction(Renderer::BlendMode::Function::SourceAlpha,
                                              additive
                                                  ? Renderer::BlendMode::Function::One
                                                  : Renderer::BlendMode::Function::OneMinusSourceAlpha);

        m_fillMesh.SetUseUV(textured);

        if (textured)
        {
            texturedShader->Bind();
            texturedShader->SetUniformMat4x4("vertex_transformation", PresetState::orthogonalProjection);
            texturedShader->SetUniformInt("texture_sampler", 0);

            if (hasCustomTexture)
            {
                customTextureDesc.Bind(0, *texturedShader);
            }
            else
            {
                assert(!m_presetState.mainTexture.expired());
                m_presetState.mainTexture.lock()->Bind(0);
            }

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        }
        else
        {
            untexturedShader->Bind();
            untexturedShader->SetUniformMat4x4("vertex_transformation", PresetState::orthogonalProjection);
        }

        m_fillMesh.Update();
        m_fillMesh.Draw();

        if (textured)
        {
            glBindTexture(GL_TEXTURE_2D, 0);
            Renderer::Sampler::Unbind(0);
        }

        fillVerts.clear();
        fillColors.clear();
        fillUVs.clear();
        fillIndices.clear();
    };

    auto flushOutlines = [&](bool additive) {
        if (lineIndices.empty())
        {
            return;
        }

        Renderer::BlendMode::SetBlendFunction(Renderer::BlendMode::Function::SourceAlpha,
                                              additive
                                                  ? Renderer::BlendMode::Function::One
                                                  : Renderer::BlendMode::Function::OneMinusSourceAlpha);

        untexturedShader->Bind();
        untexturedShader->SetUniformMat4x4("vertex_transformation", PresetState::orthogonalProjection);
        untexturedShader->SetUniformFloat("vertex_point_size", 1.0f);

        glLineWidth(1);
#ifndef USE_GLES
        glEnable(GL_LINE_SMOOTH);
#endif

        m_outlineMesh.Update();
        m_outlineMesh.Draw();

#ifndef USE_GLES
        glDisable(GL_LINE_SMOOTH);
#endif

        lineVerts.clear();
        lineColors.clear();
        lineIndices.clear();
    };

    bool hasBatchState{false};
    bool batchAdditive{false};
    bool batchTextured{false};

    for (int instance = 0; instance < m_instances; instance++)
    {
        m_perFrameContext.LoadStateVariables(m_presetState, *this, instance);
        m_perFrameContext.ExecutePerFrameCode();

        int sides = static_cast<int>(*m_perFrameContext.sides);
        if (sides < 3)
        {
            sides = 3;
        }
        if (sides > 100)
        {
            sides = 100;
        }

        const bool additive = static_cast<int>(*m_perFrameContext.additive) != 0;
        const bool textured = static_cast<int>(*m_perFrameContext.textured) != 0;

        if (!hasBatchState)
        {
            batchAdditive = additive;
            batchTextured = textured;
            hasBatchState = true;
        }
        else if (additive != batchAdditive)
        {
            flushFills(batchAdditive, batchTextured);
            flushOutlines(batchAdditive);
            batchAdditive = additive;
            batchTextured = textured;
        }
        else if (textured != batchTextured)
        {
            flushFills(batchAdditive, batchTextured);
            if (!batchAdditive)
            {
                flushOutlines(batchAdditive);
            }
            batchTextured = textured;
        }

        const float centerX = static_cast<float>(*m_perFrameContext.x * 2.0 - 1.0);
        const float centerY = static_cast<float>(*m_perFrameContext.y * -2.0 + 1.0);
        const float rad = static_cast<float>(*m_perFrameContext.rad);
        const float baseAng = static_cast<float>(*m_perFrameContext.ang) + pi * 0.25f;
        const float aspectY = m_presetState.renderContext.aspectY;

        // x = f*255.0 & 0xFF = (f*255.0) % 256
        // f' = x/255.0 = f % (256/255)
        // 1.0 -> 255 (0xFF)
        // 2.0 -> 254 (0xFE)
        // -1.0 -> 0x01
        const auto centerColor = Renderer::Color::Modulo(Renderer::Color(static_cast<float>(*m_perFrameContext.r),
                                                                         static_cast<float>(*m_perFrameContext.g),
                                                                         static_cast<float>(*m_perFrameContext.b),
                                                                         static_cast<float>(*m_perFrameContext.a)));

        const auto rimColor = Renderer::Color::Modulo(Renderer::Color(static_cast<float>(*m_perFrameContext.r2),
                                                                      static_cast<float>(*m_perFrameContext.g2),
                                                                      static_cast<float>(*m_perFrameContext.b2),
                                                                      static_cast<float>(*m_perFrameContext.a2)));

        const uint32_t baseVertex = static_cast<uint32_t>(fillVerts.size());

        fillVerts.emplace_back(centerX, centerY);
        fillColors.push_back(centerColor);

        const float invSides = 1.0f / static_cast<float>(sides);
        const float texAng = static_cast<float>(*m_perFrameContext.tex_ang) + pi * 0.25f;
        const float invTexZoom = textured ? (0.5f / static_cast<float>(*m_perFrameContext.tex_zoom)) : 0.0f;

        if (textured)
        {
            fillUVs.emplace_back(0.5f, 0.5f);
        }

        for (int i = 0; i < sides; i++)
        {
            const float cornerProgress = static_cast<float>(i) * invSides;
            const float angle = cornerProgress * pi * 2.0f + baseAng;

            fillVerts.emplace_back(centerX + rad * cosf(angle) * aspectY,
                                   centerY + rad * sinf(angle));
            fillColors.push_back(rimColor);

            if (textured)
            {
                const float uvAngle = cornerProgress * pi * 2.0f + texAng;
                fillUVs.emplace_back(0.5f + cosf(uvAngle) * invTexZoom * textureAspectY,
                                     1.0f - (0.5f - sinf(uvAngle) * invTexZoom)); // Vertical flip required!
            }
        }

        for (int i = 0; i < sides; i++)
        {
            const uint32_t next = static_cast<uint32_t>((i + 1) % sides);
            fillIndices.push_back(baseVertex);
            fillIndices.push_back(baseVertex + 1 + static_cast<uint32_t>(i));
            fillIndices.push_back(baseVertex + 1 + next);
        }

        if (*m_perFrameContext.border_a > 0.0001f)
        {
            const Renderer::Color borderColor(static_cast<float>(*m_perFrameContext.border_r),
                                              static_cast<float>(*m_perFrameContext.border_g),
                                              static_cast<float>(*m_perFrameContext.border_b),
                                              static_cast<float>(*m_perFrameContext.border_a));

            for (int iteration = 0; iteration < outlineIterations; iteration++)
            {
                const float offX = outlineOffsetsX[iteration];
                const float offY = outlineOffsetsY[iteration];
                const uint32_t lineBase = static_cast<uint32_t>(lineVerts.size());

                for (int i = 0; i < sides; i++)
                {
                    const auto& p = fillVerts[baseVertex + 1 + static_cast<size_t>(i)];
                    lineVerts.emplace_back(p.X() + offX, p.Y() + offY);
                    lineColors.push_back(borderColor);
                }

                for (int i = 0; i < sides; i++)
                {
                    const uint32_t next = static_cast<uint32_t>((i + 1) % sides);
                    lineIndices.push_back(lineBase + static_cast<uint32_t>(i));
                    lineIndices.push_back(lineBase + next);
                }
            }
        }
    }

    flushFills(batchAdditive, batchTextured);
    flushOutlines(batchAdditive);

    Renderer::Mesh::Unbind();
    Renderer::Shader::Unbind();
    Renderer::BlendMode::SetBlendActive(false);
}

} // namespace MilkdropPreset
} // namespace libprojectM
