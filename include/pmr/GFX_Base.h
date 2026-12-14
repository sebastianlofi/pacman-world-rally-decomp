#ifndef PMR_GFX_BASE_H
#define PMR_GFX_BASE_H

#include "pmr/types.h"

class Vector;
class Vector2;
class Vector3;
class Quaternion;
class Matrix;
class Plane;
class TimeService;
struct Color;
struct Vector2i;
struct BoundingBox;
template <class T> struct Set;
namespace sbi { namespace Shape { struct Header; } }

#include "pmr/GfxTypes.h"
#include "pmr/Singleton.h"

namespace Gfx {

class GFX_Base : public Singleton<GFX_Base>
{
public:
    GFX_Base();
    virtual ~GFX_Base();
    virtual bool Init(TimeService* time);
    virtual void BeginScene();
    virtual void DrawScene();
    virtual void EndScene();
    virtual bool CanCreateNewDisplay() const;
    virtual bool SetCurrentDisplay(u32 index);
    virtual u32 GetCurrentDisplay();
    virtual void DestroyDisplay(u32 index);
    virtual void SetDisplaySize(u32 index, u32 w, u32 h, float ratio, u32 c);

    class TimeBars;

    u8 m_initialised;
    TimeService* m_time;

    void ClearScene(u32 count);
    void SetDisplayFormat(OutputFormat f);
    OutputFormat GetDisplayFormat();
    void SetDisplayPosition(int x, int y);
    void GetDisplaySize(int* w, int* h);
    u32 GetDisplayWidth();
    u32 GetDisplayHeight();
    u32 GetDisplayBitDepth();
    float GetDisplayRatio();
    void LockFrameRate(u32 fps);
    u32 GetVSyncCount();
    u32 GetTargetFrameRate();
    void SetVSyncWait(u32 count);
    void SetBackgroundColor(Color c);
    void EnableClearBuffer(bool on);
    void SwapBuffers(bool wait);
    void ClearBuffer();
    void LoadBuffer(const void* data, u32 w, u32 h, PixelType type, float scale, DisplayScale mode);
    void SaveBuffer(void (*fn)(const void*, u32, u32, PixelType, float));
    void RevertBuffer();
    void SetCurrentViewport(ViewIndex view);
    ViewIndex GetCurrentViewport();
    void SetViewportSize(u32 x, u32 y, u32 w, u32 h, ViewScale scale);
    void GetViewportSize(int* x, int* y, int* w, int* h);
    u32 GetViewportWidth();
    u32 GetViewportHeight();
    void GetInterfaceRect(Vector* rect);
    float GetViewportRelativeAspect();
    void SetViewportState(ViewIndex view, bool on);
    bool IsViewportEnabled(ViewIndex view);
    Set<ViewIndex> GetViewportStates();
    void SetFog(FogType type, float n, float f, Color c);
    void EnableFog(bool on);
    void SetOverlay(Color c, BlendMode mode, bool front);
    void SetEdgeBlur(const Vector2& center, u16 texture, float a, float b);
    void SetWorldMatrix(const Matrix& m);
    void SetCameraMatrix(const Matrix& m);
    void SetCameraMatrix(const Vector& pos, const Vector& at, const Vector& up, const Vector& right);
    void SetViewScale(const Vector& scale);
    void SetAsOrthoView(bool on);
    const Vector& GetCameraPosition();
    const Vector& GetCameraPosition(ViewIndex view);
    int GetAllCameraPositions(CameraPosition* out);
    void GetCameraOrientation(Vector* right, Vector* up, Vector* at);
    void GetCameraOrientation(ViewIndex view, Vector* right, Vector* up, Vector* at);
    float FindMinCameraDistSquared(const Vector& p);
    void SetProjectionAngle(float angle);
    float GetProjectionAngle();
    void SetClipDistances(float n, float f);
    void SetNearClipDistance(float n);
    void SetFarClipDistance(float f);
    float GetFarClipDistance();
    const Plane* GetFrustumPlane(u32 index);
    void SetUseScreenSpace(bool on);
    void EnableLOD(bool on);
    int FrustumSphereTest(const Vector& c, float r);
    int FrustumSphereTestAny(const Vector& c, float r);
    Set<ViewIndex> FrustumSphereTestAll(const Vector& c, float r);
    void WorldTo2DSpace(const Vector& p, Vector* out);
    void Convert2DSpaceToWorldSpace(const Vector2i& p, Vector* a, Vector* b);
    void WorldToProjectedSpace(const Vector& p, Vector* out);
    void ProjectedTo2DSpace(const Vector& p, Vector2* out);
    Vector2 ScreenToLogical(const Vector2i& p);
    Vector2i LogicalToScreen(const Vector2& p);
    void ProcessTexture(const TexHeader& h);
    u16 LoadTexture(const TexHeader& h);
    void UnloadTexture(u16 id);
    const TexHeader* GetTextureHeader(u16 id);
    void GetTextureSize(u16 id, u16* w, u16* h);
    void SetTextureFilter(TextureFilter f);
    void SetTextureFunction(TextureFunction f);
    void SetEnvironmentMaps(u16 a, u16 b, u16 c, float x, float y, bool on);
    void SetEnvironmentMapMode(u16 mode);
    void PushDrawCmd(const DrawCmd& cmd);
    void PopDrawCmd(u32 count);
    void AddAmbientLight(Color c);
    void AddDirectionalLight(Color c, const Vector& dir);
    void AddPointLight(Color c, const Vector& pos, float range);
    void AddSpotLight(Color c, const Vector& pos, float range, const Vector& dir, float angle);
    void NewLightState();
    void SetShadowLight(const Vector3& dir, float strength);
    void* CreateLine(u32 count, BlendMode mode, u32 layer, bool a);
    void* CreateBitBlt(u32 count, u32 texture, Color c, BlendMode mode, u32 layer, bool a, bool b);
    void* CreateSpriteAligned(u32 count, u32 texture, Color c, BlendMode mode, u32 layer, bool a);
    void* CreateSpriteRotated(u32 count, u32 texture, Color c, BlendMode mode, u32 layer, bool a);
    void* CreateQuadFlat(u32 count, u32 texture, Color c, BlendMode mode, u32 layer, bool a);
    void* CreateQuadShaded(u32 count, u32 texture, BlendMode mode, u32 layer, bool a);
    void* CreateTriFan(u32 count, u32 texture, Color c, BlendMode mode, u32 layer, bool a);
    void SetQuadRepeat(bool u, bool v);
    void Add(const Flat::Line& p);
    void Add(const Flat::BitBlt& p);
    void Add(const Flat::SpriteA& p);
    void Add(const Flat::SpriteR& p);
    void Add(const Flat::QuadF& p);
    void Add(const Flat::QuadS& p);
    void Add(const Flat::VertexF& p);
    void Add3DLine(const Vector& a, const Vector& b, Color c);
    void Add3DLine(const Vector& a, const Vector& b, Color c, Set<ViewIndex> views);
    void Add3DLine(const Vector& a, Color ca, const Vector& b, Color cb, BlendMode mode);
    Line3D* Add3DLine();
    void Add3DSprite(const Sprite& s);
    Sprite* Add3DSprite(u16 texture);
    void AddHeatSprite(const HeatSprite& s);
    HeatSprite* AddHeatSprite(u16 texture);
    void Add3DTriangle(const AlphaTri& t);
    AlphaTri* Add3DTriangle();
    void BeginGroup_TriFlat(u16 texture, BlendMode mode);
    TriShaded* BeginGroup_TriShaded(u16 texture, BlendMode mode);
    QuadFlat* BeginGroup_QuadFlat(u16 texture, BlendMode mode);
    void EndGroup(u32 count);
    u16 ShapeVersion();
    void DrawShape_MatrixNotCached(const sbi::Shape::Header& h, const Matrix& m, Set<ViewIndex> views, bool b);
    void DrawShape(const sbi::Shape::Header& h, const Matrix& m, Set<ViewIndex> views);
    void DrawShape(const sbi::Shape::Header& h, const Quaternion& q, const Vector& pos, const Vector& scale);
    void DrawSphere(const Vector& c, float r, const Color col, char wire);
    void DrawBoundingBox(const Vector& pos, const BoundingBox& box, const Color c);
    void DrawBoundingBox(const Matrix& m, const BoundingBox& box, const Color c);
    void AnimExtractKeyFrame(const AnimationData* data, float t, AnimNode* nodes, u32 count);
    void AnimCombineKeyFrame(const AnimationData* data, float t, AnimNode* nodes, u32 count);
    void AnimTraverseHeirarchyToMatrices(const AnimNode* node, u32 count, AnimFrame* frame);
    void DrawAnimShapeAux(const sbi::Shape::Header& h, const AnimFrame* frame, u32 count, const Matrix& m);
    void SetTextColor(Color c);
    u32 AddFont(u16 texture, float w, float h, u32 count, float spacing, int first);
    u32 AddFont(const FontHeader& h, u16 texture);
    void ReleaseFont(u32 font);
    void SetCharacterSpacing(u32 font, u8 c, float before, float after);
    void GetPrintRect(const char* text, u32 font, float scale, float* w, float* h);
    void FontManagerInit();

    static bool CreateGFX();
    void SetFullScreen(bool on);

    static ColorPicker* m_pColorPicker;
    static FontManager* m_pFontManager;
    static DrawCmdManager* m_pDrawCmdManager;
    static LightStateManager* m_pLightManager;
    static SceneManager* m_pSceneManager;
    static TextureManager* m_pTextureManager;
    static ShaderManager* m_pShaderManager;
    static RenderStateManager* m_pRenderStateManager;
    static Viewport* m_pView;
    static Display* m_pDisplay;
    static Interface* m_pInterface;
    static TimeBars mTimeBar;
};

} // namespace Gfx

#endif
