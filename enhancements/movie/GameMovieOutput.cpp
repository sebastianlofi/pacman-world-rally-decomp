#include "movie/GameMovieOutput.h"

#include "movie/Yuv.h"

namespace pmr { namespace enh { namespace movie {

namespace {
enum : unsigned
{
    kAllAttribBits = 0x000FFFFF, kProjection = 0x1701, kModelview = 0x1700, kTexture2D = 0x0DE1,
    kBlend = 0x0BE2, kDepthTest = 0x0B71, kCullFace = 0x0B44, kAlphaTest = 0x0BC0, kLighting = 0x0B50,
    kFog = 0x0B60, kStencilTest = 0x0B90, kScissorTest = 0x0C11,
    kTexMinFilter = 0x2801, kTexMagFilter = 0x2800, kLinear = 0x2601, kTexWrapS = 0x2802, kTexWrapT = 0x2803,
    kClampToEdge = 0x812F, kTextureEnv = 0x2300, kTextureEnvMode = 0x2200, kReplace = 0x1E01,
    kUnpackAlignment = 0x0CF5, kRgba = 0x1908, kUnsignedByte = 0x1401, kQuads = 0x0007,
};

// GL 1.x textures are powers of two; the picture sits in the top-left corner.
int PowerOfTwo(int n)
{
    int p = 1;
    while (p < n)
        p <<= 1;
    return p;
}
}

bool GameMovieOutput::Open(const MovieInfo& info)
{
    Close();
    m_info = info;
    m_w = info.width > 0 ? PowerOfTwo(info.width) : 0;
    m_h = info.height > 0 ? PowerOfTwo(info.height) : 0;
    if (m_w <= 0 || m_h <= 0 || m_w > 4096 || m_h > 4096)
        return false;
    m_rgba.assign((size_t)m_w * m_h * 4, 0);
    m_have = false;
    m_uploaded = false;
    // Sound is optional: without it the movie still plays, silent, on the caller's clock.
    m_soundOpen = m_sound && info.audioRate > 0 && info.audioChannels > 0 && m_sound->Open(info);
    m_open = true;
    return true;
}

void GameMovieOutput::Close()
{
    if (m_soundOpen)
        m_sound->Close();
    m_soundOpen = false;
    m_open = false;
    m_have = false;
}

void GameMovieOutput::ShowFrame(const VideoFrame& f)
{
    if (!m_open || f.width <= 0 || f.height <= 0 || f.width > m_w || f.height > m_h)
        return;
    YuvToRgba(f, m_rgba.data(), m_w * 4);
    m_have = true;
    m_uploaded = false;
}

void GameMovieOutput::QueueAudio(const int16_t* pcm, int frames)
{
    if (m_soundOpen)
        m_sound->QueueAudio(pcm, frames);
}

int64_t GameMovieOutput::AudioQueuedFrames() const
{
    return m_soundOpen ? m_sound->AudioQueuedFrames() : 0;
}

int64_t GameMovieOutput::AudioPlayedFrames() const
{
    return m_soundOpen ? m_sound->AudioPlayedFrames() : 0;
}

void GameMovieOutput::PauseAudio(bool paused)
{
    if (m_soundOpen)
        m_sound->PauseAudio(paused);
}

void GameMovieOutput::Draw(const PromptGlyphGl& gl, int width, int height)
{
    if (!m_open || !gl.PushAttrib || width <= 0 || height <= 0)
        return;
    gl.PushAttrib(kAllAttribBits);
    if (m_have && !m_uploaded) {
        if (!m_texture) {
            gl.GenTextures(1, &m_texture);
            gl.BindTexture(kTexture2D, m_texture);
            gl.TexParameteri(kTexture2D, kTexMinFilter, (int)kLinear);
            gl.TexParameteri(kTexture2D, kTexMagFilter, (int)kLinear);
            gl.TexParameteri(kTexture2D, kTexWrapS, (int)kClampToEdge);
            gl.TexParameteri(kTexture2D, kTexWrapT, (int)kClampToEdge);
        }
        gl.BindTexture(kTexture2D, m_texture);
        gl.PixelStorei(kUnpackAlignment, 4);
        gl.TexImage2D(kTexture2D, 0, (int)kRgba, m_w, m_h, 0, kRgba, kUnsignedByte, m_rgba.data());
        gl.PixelStorei(kUnpackAlignment, 1);   // the game's setting (Display4BF480::Init)
        m_uploaded = true;
    }
    gl.Viewport(0, 0, width, height);
    gl.MatrixMode(kProjection);
    gl.PushMatrix();
    gl.LoadIdentity();
    gl.Ortho(0.0, (double)width, (double)height, 0.0, -1.0, 1.0);
    gl.MatrixMode(kModelview);
    gl.PushMatrix();
    gl.LoadIdentity();
    for (unsigned cap : { kDepthTest, kCullFace, kAlphaTest, kLighting, kFog, kStencilTest, kScissorTest, kBlend })
        gl.Disable(cap);
    // Black over whatever the game drew this frame (the movie owns the screen while it plays).
    gl.Disable(kTexture2D);
    gl.Color4ub(0, 0, 0, 255);
    gl.Begin(kQuads);
    gl.Vertex2f(0.0f, 0.0f);
    gl.Vertex2f((float)width, 0.0f);
    gl.Vertex2f((float)width, (float)height);
    gl.Vertex2f(0.0f, (float)height);
    gl.End();
    if (m_have && m_texture) {
        FitRect r = FitPicture(m_info, width, height);
        float u = (float)m_info.width / (float)m_w, v = (float)m_info.height / (float)m_h;
        gl.Enable(kTexture2D);
        gl.BindTexture(kTexture2D, m_texture);
        gl.TexEnvf(kTextureEnv, kTextureEnvMode, (float)kReplace);
        gl.Color4ub(255, 255, 255, 255);
        gl.Begin(kQuads);
        gl.TexCoord2f(0.0f, 0.0f);
        gl.Vertex2f(r.x, r.y);
        gl.TexCoord2f(u, 0.0f);
        gl.Vertex2f(r.x + r.w, r.y);
        gl.TexCoord2f(u, v);
        gl.Vertex2f(r.x + r.w, r.y + r.h);
        gl.TexCoord2f(0.0f, v);
        gl.Vertex2f(r.x, r.y + r.h);
        gl.End();
    }
    gl.PopMatrix();   // modelview
    gl.MatrixMode(kProjection);
    gl.PopMatrix();
    gl.PopAttrib();
}

} } }
