#include "textrenderer.h"
#include "qdebug.h"
#include <QImage>
#include <QFile>
#include <QTextStream>
#include <QOpenGLFunctions_4_5_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLBuffer>
#include <QImage>

constexpr static const char* c_FontConfigFileName = "Arial.fnt";
constexpr static const char* c_ResourceFontPath = ":/resources/fonts/";

constexpr static const int kGlyphAtlasTexUnitId = 10;

#define BUFFER_OFFSET(i) ((char *)NULL + (i))

TextRenderer::TextRenderer()
{}

TextRenderer::~TextRenderer()
{
    Destroy();
}

void TextRenderer::Initialize(QOpenGLFunctions_4_5_Core *pGLFuncs)
{
    m_pGLFuncs = pGLFuncs;
    Q_ASSERT(m_pGLFuncs != nullptr);

    ParseFontConfig();
    InitGlyphAtlasTexture();
    InitGlyphShaders();
}

void TextRenderer::Destroy()
{
    // QScopedPointer(s) are released automatically

    // release GL resources
    m_pGLFuncs->glBindTexture(GL_TEXTURE_2D, 0);
    m_pGLFuncs->glDeleteTextures(1, &m_GlyphAtlasTextureId);

    //
    m_pGLFuncs = nullptr;
}

void TextRenderer::AddText(const QString& Text, const QPointF& PosScreen, const QVector3D& Colour)
{
    m_TextDataVector.push_back({Text, PosScreen, Colour});
}

void TextRenderer::UploadBuffersToGPU()
{
    Q_ASSERT(! m_TextDataVector.empty());

    const float Scale = 3.0f; //TODO

    float WF = 1.0f / m_pGlyphAtlas->width();
    float HF = 1.0f / m_pGlyphAtlas->height();

    //TODO - add case for white space !

    // prepare text data

    QVector<float> GlyphVertexQuadVector;

    int idx = 0;
    int StartIndex = 0;
    int VertexCount = 0;

    m_TextRenderDataVector.resize(m_TextDataVector.size());
    for (const TextData& TextData : m_TextDataVector)
    {
        // prepare text data for upload
        float Advance = 0.0;

        for (const QChar& Char : TextData.Text)
        {
            //const QChar& Char = TextData.Text[i];
            char CharId = Char.toLatin1();

            QMap<char, Font::GlyphMetric>::const_iterator It = m_Font.GlyphMetricMap.find(CharId);
            if (It != m_Font.GlyphMetricMap.cend())
            {
                const Font::GlyphMetric& GM = *It;

                float Width = GM.Width - m_Font.Header.Padding;
                float Height = GM.Height - m_Font.Header.Padding;

                // glyph pos
                float XPos = TextData.PosScreen.x() + GM.XOffset * Scale + Advance;
                float YPos = TextData.PosScreen.y() + (m_Font.Header.Base - GM.Height - GM.YOffset) * Scale;

                float WidthPos = Width * Scale;
                float HeightPos = Height * Scale;

                // glpyh texture coords (UV)
                float UX = GM.X * WF;
                float VY = GM.Y * HF;
                float UW = UX + Width * WF;
                float VH = VY + Height * HF;
                // update VBO for each character
                // glyph quad composed of 2 triangles
                float GlyphVertexQuad[4 * 6] = {
                    // 1st triangle
                    XPos,            YPos + HeightPos, UX, VY, // 4 floats per vertex attribute
                    XPos,            YPos,             UX, VH,
                    XPos + WidthPos, YPos,             UW, VH,
                    // 2nd triangle
                    XPos,            YPos + HeightPos, UX, VY,
                    XPos + WidthPos, YPos,             UW, VH,
                    XPos + WidthPos, YPos + HeightPos, UW, VY
                };

                //QImage glyph = m_pGlyphAtlas->copy(GM.X, GM.Y, GM.Width, GM.Height); // debug
                //glyph.save("D:/Qt_Projects/Qt_FFT_Ocean_GL/resources/fonts/glyph_dump.png"); //debug

                for (float coord : GlyphVertexQuad)
                    GlyphVertexQuadVector.append(coord);

                // advance to the next glyph
                Advance += (GM.XAdvance - 2 * m_Font.Header.Padding) * Scale;
            }
        }

        // prepare rendering data
        VertexCount = TextData.Text.size() * 6;

        m_TextRenderDataVector[idx ++] = {StartIndex, VertexCount};

        StartIndex += VertexCount;
    }


    // upload text to GPU

    // vertex buffer
    m_pTextBuffer.reset(new QOpenGLBuffer(QOpenGLBuffer::VertexBuffer));
    bool Success = m_pTextBuffer->create();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to create buffer!";
    }
    m_pTextBuffer->setUsagePattern(QOpenGLBuffer::StaticDraw);

    m_pTextBuffer->bind();
    m_pTextBuffer->allocate(&GlyphVertexQuadVector[0], GlyphVertexQuadVector.size() * sizeof(float));
    m_pTextBuffer->release();

    m_VertexCount = GlyphVertexQuadVector.size() / 4; // 4 floats per vertex attribute

    // VAO
    m_pTextVAO.reset(new QOpenGLVertexArrayObject());
    Success = m_pTextVAO->create();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to create VAO!";
    }
    // setup VAO state
    m_pTextVAO->bind();

    m_pTextBuffer->bind();

    // the buffer has to be bound at this point
    m_pTextProgram->setAttributeArray(m_GlyphAttributeLoc, GL_FLOAT, BUFFER_OFFSET(0), 4, 4 * sizeof(float));
    m_pTextProgram->enableAttributeArray(m_GlyphAttributeLoc);

    m_pTextVAO->release();
    m_pTextBuffer->release();
}

void TextRenderer::ResizeView(const QRect& View)
{
    if (! m_IsTextUploadedToGPU)
    {
        UploadBuffersToGPU();
        m_IsTextUploadedToGPU = true;
    }

    m_pTextProgram->bind();

    // using an Ortho projection matrix with the window size allows us to supply
    // text glyhp coords in pixels (window coords)
    QMatrix4x4 ProjMatrix;
    ProjMatrix.setToIdentity();
    ProjMatrix.ortho(View.x(), View.width(), View.y(), View.height(), -1.0f, 1.0f);

    m_pTextProgram->setUniformValue(m_ProjMatrixUniformLoc, ProjMatrix);

    m_pTextProgram->release();
}


void TextRenderer::ParseFontConfig()
{
    // read font config
    QString c_FontConfigPath(c_ResourceFontPath);
    c_FontConfigPath += c_FontConfigFileName;

    QFile FontConfig(c_FontConfigPath);
    bool Success = FontConfig.open(QFile::OpenModeFlag::ReadOnly | QFile::OpenModeFlag::Text);
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to read " << c_FontConfigPath;
        return;
    }

    // parse font config file
    QTextStream FontConfigStream(&FontConfig);
    while (! FontConfigStream.atEnd())
    {
        QString Line = FontConfigStream.readLine();
        ParseLine(Line);
    }
}

void TextRenderer::ParseLine(const QString& Line)
{
    if (Line.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << " Empty line! Skip!";
        return;
    }

    QStringList Tokens = Line.split(" ", Qt::SkipEmptyParts);
    bool isCharLine = Tokens[0] == "char";

    Font::GlyphMetric GlyphMetric;
    for (int i = 0; i < Tokens.size(); ++ i)
    {
        const QString& Token = Tokens[i];
        if (! Token.isEmpty())
        {
            if (isCharLine) // parse glyph data
            {
                ParseGlyphToken(Token, GlyphMetric);
            }
            else // parse header data
            {
                ParseHeaderToken(Token);
            }
        }
    }

    if (isCharLine && GlyphMetric.IsValid())
    {
        // at this point the GLyph is populated and can be added to list
        m_Font.GlyphMetricMap[GlyphMetric.Id] = std::move(GlyphMetric);
    }
}

void TextRenderer::ParseHeaderToken(const QString& Token)
{
    QStringList SubTokens = Token.split("=");
    if (SubTokens.size() == 1)
    {
        return; // skip simple tokens
    }
    if (SubTokens.size() != 2)
    {
        qDebug() << Q_FUNC_INFO << "Invalid token!" << Token << " Abort!";
        return;
    }

    if (SubTokens[0] == "face") // font face aka name
    {
        if (ParseString(SubTokens[1], m_Font.Header.Name))
        {
            qDebug() << Q_FUNC_INFO << "Font name: " << m_Font.Header.Name;
        }
    }
    else if (SubTokens[0] == "padding") // font glyph padding
    {
        int Val = 0;
        if (ParseInt(SubTokens[1], Val))
        {
            m_Font.Header.Padding = Val;
            qDebug() << Q_FUNC_INFO << "Font padding: " << m_Font.Header.Padding;
        }
    }
    else if (SubTokens[0] == "size") // font size
    {
        int Val = 0;
        if (ParseInt(SubTokens[1], Val))
        {
            m_Font.Header.Size = Val;
            qDebug() << Q_FUNC_INFO << "Font size: " << m_Font.Header.Size;
        }
    }
    else if (SubTokens[0] == "lineHeight") // line height
    {
        int Val = 0;
        if (ParseInt(SubTokens[1], Val))
        {
            m_Font.Header.LineHeight = Val;
            qDebug() << Q_FUNC_INFO << "Font lineHeight: " << m_Font.Header.LineHeight;
        }
    }
    else if (SubTokens[0] == "base") // base
    {
        int Val = 0;
        if (ParseInt(SubTokens[1], Val))
        {
            m_Font.Header.Base = Val;
            qDebug() << Q_FUNC_INFO << "Font base: " << m_Font.Header.Base;
        }
    }
    else if (SubTokens[0] == "scaleW") // scaleW
    {
        int Val = 0;
        if (ParseInt(SubTokens[1], Val))
        {
            m_Font.Header.ScaleW = Val;
            qDebug() << Q_FUNC_INFO << "Font scaleW: " << m_Font.Header.ScaleW;
        }
    }
    else if (SubTokens[0] == "scaleH") // scaleH
    {
        int Val = 0;
        if (ParseInt(SubTokens[1], Val))
        {
            m_Font.Header.ScaleH = Val;
            qDebug() << Q_FUNC_INFO << "Font scaleH: " << m_Font.Header.ScaleH;
        }
    }
    else if (SubTokens[0] == "file") // glyph atlas name
    {
        if (ParseString(SubTokens[1], m_Font.Header.GlyphAtlasName))
        {
            qDebug() << Q_FUNC_INFO << "Font glyph atlas name: " << m_Font.Header.GlyphAtlasName;
        }
    }
    else if (SubTokens[0] == "count") // glyph count
    {
        int Val = 0;
        if (ParseInt(SubTokens[1], Val))
        {
            m_Font.Header.GlyphCount = Val;
            qDebug() << Q_FUNC_INFO << "Font glyph count: " << m_Font.Header.GlyphCount;
        }
    }
}

void TextRenderer::ParseGlyphToken(const QString& Token, Font::GlyphMetric& GlyphOut)
{
    QStringList SubTokens = Token.split("=");
    if (SubTokens.size() == 1)
    {
        return; // skip simple tokens
    }
    if (SubTokens.size() != 2)
    {
        qDebug() << Q_FUNC_INFO << "Invalid token!" << Token << " Abort!";
        return;
    }

    if (SubTokens[0] == "id") // glyph id
    {
        int Val = 0;
        if (ParseInt(SubTokens[1], Val))
        {
            GlyphOut.Id = Val;
            qDebug() << Q_FUNC_INFO << "Glyph id: " << GlyphOut.Id;
        }
    }
    else if (SubTokens[0] == "x") // glyph x
    {
        int Val = 0;
        if (ParseInt(SubTokens[1], Val))
        {
            GlyphOut.X = Val;
            qDebug() << Q_FUNC_INFO << "Glyph x: " << GlyphOut.X;
        }
    }
    else if (SubTokens[0] == "y") // glyph y
    {
        int Val = 0;
        if (ParseInt(SubTokens[1], Val))
        {
            GlyphOut.Y = Val;
            qDebug() << Q_FUNC_INFO << "Glyph y: " << GlyphOut.Y;
        }
    }
    else if (SubTokens[0] == "width") // glyph width
    {
        int Val = 0;
        if (ParseInt(SubTokens[1], Val))
        {
            GlyphOut.Width = Val;
            qDebug() << Q_FUNC_INFO << "Glyph width: " << GlyphOut.Width;
        }
    }
    else if (SubTokens[0] == "height") // glyph height
    {
        int Val = 0;
        if (ParseInt(SubTokens[1], Val))
        {
            GlyphOut.Height = Val;
            qDebug() << Q_FUNC_INFO << "Glyph height: " << GlyphOut.Height;
        }
    }
    else if (SubTokens[0] == "xoffset") // glyph xoffset
    {
        int Val = 0;
        if (ParseInt(SubTokens[1], Val))
        {
            GlyphOut.XOffset = Val;
            qDebug() << Q_FUNC_INFO << "Glyph xoffset: " << GlyphOut.XOffset;
        }
    }
    else if (SubTokens[0] == "yoffset") // glyph yoffset
    {
        int Val = 0;
        if (ParseInt(SubTokens[1], Val))
        {
            GlyphOut.YOffset = Val;
            qDebug() << Q_FUNC_INFO << "Glyph yoffset: " << GlyphOut.YOffset;
        }
    }
    else if (SubTokens[0] == "xadvance") // glyph xadvance
    {
        int Val = 0;
        if (ParseInt(SubTokens[1], Val))
        {
            GlyphOut.XAdvance = Val;
            qDebug() << Q_FUNC_INFO << "Glyph xadvance: " << GlyphOut.XAdvance;
        }
    }
}

bool TextRenderer::ParseInt(const QString& ValueStr, int& IntOut)
{
    bool OK = false;
    int Value = ValueStr.toInt(&OK);
    if (! OK)
    {
        qDebug() << Q_FUNC_INFO << "Invalid size! Abort!";
        return false;
    }
    IntOut = Value;
    return true;
}

bool TextRenderer::ParseString(const QString& ValueStr, QString& StrOut)
{
    QStringList SubTokens = ValueStr.split("\"");
    if (SubTokens.size() != 3)
    {
        qDebug() << Q_FUNC_INFO << "Failed to parse str value: " << ValueStr << " Abort!";
        return false;
    }
    StrOut = SubTokens[1];
}

void TextRenderer::InitGlyphAtlasTexture()
{
    m_pGlyphAtlas.reset(new QImage());

    // read font PNG - only 1 font for now - Arial
    const QString c_FontImagePath(c_ResourceFontPath + m_Font.Header.GlyphAtlasName);
    bool Success = m_pGlyphAtlas->load(c_FontImagePath, "PNG");
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to read " << c_FontImagePath;
        return;
    }

 //   m_pGlyphAtlas->save("D:/Qt_Projects/Qt_FFT_Ocean_GL/resources/fonts/font_dump.png"); //debug

    // NOTE! This SDF (Signed Distance Field) texture uses only the RED channel
    // so we setup GL to unpack only 1 channel instead of 4
    //m_pGLFuncs->glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    m_pGLFuncs->glGenTextures(1, &m_GlyphAtlasTextureId);

    m_pGLFuncs->glActiveTexture(GL_TEXTURE0 + kGlyphAtlasTexUnitId);
    m_pGLFuncs->glBindTexture(GL_TEXTURE_2D, m_GlyphAtlasTextureId);
    // allocate memory and load the texture data
    m_pGLFuncs->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, m_pGlyphAtlas->width(), m_pGlyphAtlas->height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, m_pGlyphAtlas->bits()); //TODO - use GL_RED instead of GL_RGBA
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);

    m_pGLFuncs->glBindTexture(GL_TEXTURE_2D, 0);

    // revert unpacking to 4 channels
    //m_pGLFuncs->glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
}

void TextRenderer::InitGlyphShaders()
{
    m_pTextProgram.reset(new QOpenGLShaderProgram());
    QOpenGLShader VertexShader(QOpenGLShader::Vertex);
    bool Success = VertexShader.compileSourceFile(":/resources/shaders/Text.vert.glsl");
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to compile vertex shader!";
    }
    QOpenGLShader FragmentShader(QOpenGLShader::Fragment);
    Success = FragmentShader.compileSourceFile(":/resources/shaders/Text.frag.glsl");
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to compile fragment shader!";
    }
    Success = m_pTextProgram->addShader(&VertexShader);
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to add shader!";
    }
    Success = m_pTextProgram->addShader(&FragmentShader);
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to add shader!";
    }
    Success = m_pTextProgram->link();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to link!";
    }

    m_pTextProgram->bind();
    m_GlyphAttributeLoc = m_pTextProgram->attributeLocation("a_GlyphData");

    int GlyphAtlasSamplerLoc = m_pTextProgram->uniformLocation("u_GlyphAtlasSampler");
    m_pTextProgram->setUniformValue(GlyphAtlasSamplerLoc, kGlyphAtlasTexUnitId);

    m_ProjMatrixUniformLoc = m_pTextProgram->uniformLocation("u_ProjMatrix");
    m_ColourUniformLoc = m_pTextProgram->uniformLocation("u_Colour");

    m_pTextProgram->release();
}

void TextRenderer::Render(int Index)
{
    Q_ASSERT(Index < m_TextRenderDataVector.size());

    m_pGLFuncs->glEnable(GL_BLEND);
    m_pGLFuncs->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);


    m_pGLFuncs->glActiveTexture(GL_TEXTURE0 + kGlyphAtlasTexUnitId);
    m_pGLFuncs->glBindTexture(GL_TEXTURE_2D, m_GlyphAtlasTextureId);

    m_pTextProgram->bind();

    m_pTextProgram->setUniformValue(m_ColourUniformLoc, m_TextDataVector[Index].Colour);

    m_pTextVAO->bind();

    m_pGLFuncs->glDrawArrays(m_IsDebugWireframeMode ? GL_LINES : GL_TRIANGLES, m_TextRenderDataVector[Index].StartIndex, m_TextRenderDataVector[Index].VertexCount);

    m_pTextVAO->release();

    m_pTextProgram->release();

    m_pGLFuncs->glDisable(GL_BLEND);
}

void TextRenderer::SetDebugWireframeMode(bool Val)
{
    m_IsDebugWireframeMode = Val;
}
