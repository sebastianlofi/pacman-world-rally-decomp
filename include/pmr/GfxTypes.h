#ifndef PMR_GFXTYPES_H
#define PMR_GFXTYPES_H

struct Vector2i;
template <class T> struct Set;

namespace Gfx {

enum ViewIndex { VIEW_0 };
enum EventType { EVENT_INITIALIZE, EVENT_BEGINSCENE, EVENT_DRAWSCENE, EVENT_ENDSCENE };
enum OutputFormat { OUTPUT_0 };
enum PixelType { PIXEL_0 };
enum DisplayScale { DISPLAYSCALE_NONE, DISPLAYSCALE_FIT_WIDTH, DISPLAYSCALE_FIT_HEIGHT };
enum BlendMode { BLEND_NONE, BLEND_0 = 0, BLEND_5 = 5 };
enum FogType { FOG_0 };
enum TextureFilter { TEXFILTER_0 };
enum TextureFunction { TEXFUNC_0 };
enum ViewScale { VIEWSCALE_0 };
enum LightType { LIGHT_DIRECTIONAL, LIGHT_POINT, LIGHT_SPOT, LIGHT_AMBIENT };

class Gfx_Event;
class ColorPicker; class Display; class DrawCmdManager; class FontManager; class Interface; class LightStateManager;
class RenderStateManager; class SceneManager; class ShaderManager; class TextureManager; class Viewport;
struct TexHeader; struct FontHeader; struct DrawCmd; struct AnimNode; struct AnimFrame; struct AnimationData;
struct CameraPosition; struct Line3D; struct TriShaded; struct QuadFlat; struct Sprite; struct HeatSprite; struct AlphaTri;
namespace Flat { struct Line; struct BitBlt; struct SpriteA; struct SpriteR; struct QuadF; struct QuadS; struct VertexF; }

} // namespace Gfx

#endif
