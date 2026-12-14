#include "pmr/types.h"
#include "pmr/GFX_Base.h"

namespace Gfx {
class GFX_PC : public GFX_Base
{
public:
    GFX_PC();
    virtual ~GFX_PC();
};
}

// FUNCTION: PMR 0x004BF240 sym=??0GFX_PC@Gfx@@QAE@XZ
// FUNCTION: PMR 0x004BF270 sym=??_GGFX_PC@Gfx@@UAEPAXI@Z
Gfx::GFX_PC::GFX_PC() {}

// FUNCTION: PMR 0x004BF260 sym=??1GFX_PC@Gfx@@UAE@XZ
Gfx::GFX_PC::~GFX_PC() {}
