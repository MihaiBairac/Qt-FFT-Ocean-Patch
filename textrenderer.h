#ifndef TEXTRENDERER_H
#define TEXTRENDERER_H

#include <QString>
#include <QSize>
#include <QMap>
#include <QScopedPointer>
#include <QPointF>
#include <QVector3D>

class QOpenGLFunctions_4_5_Core;
class QOpenGLShaderProgram;
class QOpenGLVertexArrayObject;
class QOpenGLBuffer;
class QImage;

class TextRenderer
{
public:
    TextRenderer();
    ~TextRenderer();

    void Initialize(QOpenGLFunctions_4_5_Core *pGLFuncs);
    void AddText(const QString& Text, const QPointF& PosScreen, const QVector3D& Colour);
    void ResizeView(const QRect& View);
    void Render(int Index);

    void SetDebugWireframeMode(bool Val);

private:
    struct Font
    {
        struct Header
        {
            QString Name;
            int Padding;
            int Size;
            int LineHeight;
            int Base;
            int ScaleW;
            int ScaleH;
            int GlyphCount;
            QString GlyphAtlasName;
        };

        struct GlyphMetric
        {
            char Id;
            int X;
            int Y;
            int Width;
            int Height;
            int XOffset;
            int YOffset;
            int XAdvance;

            bool IsValid() const
            {
                return Id >= 0 && Width > 0 && Height > 0;
            }
        };

        Header Header;
        QMap<char, GlyphMetric> GlyphMetricMap;
    };

    void Destroy();

    void ParseFontConfig();
    void ParseLine(const QString& Line);
    void ParseHeaderToken(const QString& Token);
    void ParseGlyphToken(const QString& Token, Font::GlyphMetric& GlyphOut);
    bool ParseInt(const QString& ValueStr, int& IntOut);
    bool ParseString(const QString& ValueStr, QString& StrOut);

    void InitGlyphAtlasTexture();
    void InitGlyphShaders();
    void UploadBuffersToGPU();

    Font m_Font;
    QScopedPointer<QImage> m_pGlyphAtlas;

    struct TextData
    {
        QString Text;
        QPointF PosScreen;
        QVector3D Colour;
    };
    QVector<TextData> m_TextDataVector;

    QOpenGLFunctions_4_5_Core *m_pGLFuncs = nullptr;

    QScopedPointer<QOpenGLShaderProgram> m_pTextProgram;
    QScopedPointer<QOpenGLBuffer> m_pTextBuffer;
    QScopedPointer<QOpenGLVertexArrayObject> m_pTextVAO;

    int m_GlyphAttributeLoc = -1;
    int m_ProjMatrixUniformLoc = -1;
    int m_ColourUniformLoc = -1;

    unsigned int m_GlyphAtlasTextureId = 0;

    struct TextRenderData
    {
        int StartIndex;
        int VertexCount;
    };
    QVector<TextRenderData> m_TextRenderDataVector;

    int m_VertexCount = 0;
    bool m_IsTextUploadedToGPU = false;

    bool m_IsDebugWireframeMode = false;
};

#endif // TEXTRENDERER_H
