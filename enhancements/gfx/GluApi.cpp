// The GLU entry points the game imports from glu32.dll, under their GLU names (C linkage, the
// GL calling convention), for the enhanced build: linked instead of glu32 / libGLU / Apple's GLU
// (library pmr_enh_glu, no source hook). They draw through glu::ActiveGL(), which the SDL3
// runtime fills when it creates the GL context.
#include "gfx/Glu.h"

using namespace pmr::enh;

extern "C" {

void PMR_GL_APIENTRY gluPerspective(double fovy, double aspect, double zNear, double zFar)
{
    glu::Perspective(glu::ActiveGL(), fovy, aspect, zNear, zFar);
}

int PMR_GL_APIENTRY gluBuild2DMipmaps(unsigned target, int components, int width, int height, unsigned format,
                                      unsigned type, const void* data)
{
    return glu::Build2DMipmaps(glu::ActiveGL(), target, components, width, height, format, type, data);
}

void* PMR_GL_APIENTRY gluNewQuadric()
{
    return glu::NewQuadric();
}

void PMR_GL_APIENTRY gluDeleteQuadric(void* quadric)
{
    glu::DeleteQuadric((glu::Quadric*)quadric);
}

void PMR_GL_APIENTRY gluSphere(void* quadric, double radius, int slices, int stacks)
{
    glu::Sphere(glu::ActiveGL(), (glu::Quadric*)quadric, radius, slices, stacks);
}

}
