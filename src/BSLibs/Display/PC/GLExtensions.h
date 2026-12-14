#ifndef PMR_DISPLAY_PC_GLEXTENSIONS_H
#define PMR_DISPLAY_PC_GLEXTENSIONS_H

#include "pmr/types.h"

typedef int (__stdcall *WglProc)();

class GLExtensions
{
public:
    u8 m_pbuffer;
    u8 m_nvMultisampleHint;
    u8 m_multisample;
    u8 m_cubeMap;
    u8 m_32bit;
    u8 m_ok;
    u8 m_s3tc;
    u8 m_vertexPrograms;
    u8 m_nvPrograms;
    u8 m_swPrograms;
    u8 pad0a[2];
    int m_texUnits;
    float m_maxAniso;
    u8 pad14[4];
    WglProc m_executeProgramNV;
    WglProc m_genProgramsNV;
    WglProc m_loadProgramNV;
    WglProc m_bindProgramNV;
    WglProc m_programParameter4fNV;
    WglProc m_trackMatrixNV;
    WglProc m_multiTexCoord2fARB;
    WglProc m_vertexAttribPointerNV;
    WglProc m_combinerParameterfvNV;
    WglProc m_combinerParameteriNV;
    WglProc m_combinerInputNV;
    WglProc m_combinerOutputNV;
    WglProc m_finalCombinerInputNV;
    WglProc m_activeTextureARB;
    WglProc m_getPixelFormatAttribivARB;
    WglProc m_getPixelFormatAttribfvARB;
    WglProc m_choosePixelFormatARB;
    WglProc m_compressedTexImage2DARB;
    WglProc m_60;
    WglProc m_64;
    WglProc m_clientActiveTextureARB;
    WglProc m_sampleCoverageARB;
    char m_name[0x800];

    GLExtensions() { Create(); }
    void Create() throw();
    void Probe();
};
PMR_OFFSET(GLExtensions, m_texUnits, 0x0C);
PMR_OFFSET(GLExtensions, m_sampleCoverageARB, 0x6C);
PMR_SIZE(GLExtensions, 0x870);

#endif
