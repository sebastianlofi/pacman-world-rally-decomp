#ifndef PMR_FMVIDEO_H
#define PMR_FMVIDEO_H

#include "pmr/types.h"
#include "pmr/Singleton.h"

namespace Gfx { enum DisplayScale { DISPLAYSCALE_0, DISPLAYSCALE_1 }; }

class FMVideo : public Singleton<FMVideo>
{
public:
    FMVideo();
    virtual ~FMVideo();
    virtual bool InitMovie(const char* name, float aspect, Gfx::DisplayScale scale, int flags);
    virtual void ReleaseMovie() {}
    virtual void Pause(bool pause) {}
    virtual int Heartbeat();
};

#endif
