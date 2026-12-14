/* fmodref.c: measures FMOD 3's mix with the game's own fmod.dll (loaded at run time; nothing of it is in this
   file), without a sound device: FSOUND_OUTPUT_NOSOUND_NONREALTIME (12 in 3.7x; FMOUT=<n> picks another),
   mixing driven by FSOUND_Update with sleeps (it follows the wall clock), the final 16-bit stereo buffer read
   by a DSP unit after the clip-and-copy unit (priority 1000). Voices are made like the game's sound effects
   (mode 0x98131 + loop: HW2D | LOADRAW | LOADMEMORY | SIGNED | MONO | 16BITS) from DC samples.

     i686-w64-mingw32-gcc -O1 -o fmodref.exe fmodref.c
     wine fmodref.exe <path\fmod.dll> ["" | stereo] [dsp priority, 1100] [hw | sw] [st | n | s]

   argv[2] non-empty: FSOUND_SetSpeakerMode(stereo) as the game does; argv[4] "sw": FSOUND_2D (software)
   instead of HW2D; argv[5] "st": stereo sample and stereo stream (tone.wav) cases, "n" / "s": per-update
   diagnostics without / with sleeps. FMCASES=<file>: only the cases listed there, one "vol pan
   master" per line, on a full-scale DC sample (the race's operating points from PMR_ENH_AUDIO_LOG);
   FMUPD=<n> updates per case instead of 8. In a case pan -2 = no SetPan (FMOD's
   default), -1 = FSOUND_STEREOPAN; FMSRC=stereo plays a full-scale stereo sample instead, FMSRC=stream a full-scale
   stereo WAV stream (full.wav, the game's stream mode 0x82002); FMSPK=<n> = FSOUND_SetSpeakerMode(n) (2 mono, 4
   stereo, 5 surround: the game's three). Several at once need a wine prefix each (in one
   prefix all but one wait). Output, one line per case: "case vol pan vol2 pan2 master -> L R
   peak L R (n frames)", L / R the mean of the last mixed block (int16).
   The fitted law: audio/Mixer.h. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef void* (__stdcall *DSPCB)(void*, void*, int, void*);
static HMODULE g;
#define F(name, ret, args) typedef ret (__stdcall *t_##name) args; static t_##name name;
F(FSOUND_SetOutput, signed char, (int))
F(FSOUND_Init, signed char, (int, int, unsigned))
F(FSOUND_Close, void, (void))
F(FSOUND_Update, void, (void))
F(FSOUND_Sample_Load, void*, (int, const char*, unsigned, int, int))
F(FSOUND_PlaySoundEx, int, (int, void*, void*, signed char))
F(FSOUND_SetVolume, signed char, (int, int))
F(FSOUND_SetPan, signed char, (int, int))
F(FSOUND_SetPaused, signed char, (int, signed char))
F(FSOUND_SetSFXMasterVolume, void, (int))
F(FSOUND_SetSpeakerMode, void, (int))
F(FSOUND_StopSound, signed char, (int))
F(FSOUND_DSP_Create, void*, (DSPCB, int, void*))
F(FSOUND_DSP_SetActive, void, (void*, signed char))
F(FSOUND_DSP_GetBufferLength, int, (void))
F(FSOUND_GetMixer, int, (void))
F(FSOUND_GetVersion, float, (void))
F(FSOUND_IsPlaying, signed char, (int))
F(FSOUND_GetCurrentPosition, unsigned, (int))
F(FSOUND_Stream_Open, void*, (const char*, unsigned, int, int))
F(FSOUND_Stream_PlayEx, int, (int, void*, void*, signed char))
F(FSOUND_Stream_Stop, signed char, (void*))
static int calls;

static double sumL, sumR; static int nfr, peakL, peakR;
static void* __stdcall Tap(void* orig, void* buf, int len, void* ud)
{
    short* s = (short*)buf; int i; calls++;
    sumL = sumR = 0; nfr = len; peakL = peakR = 0;
    for (i = 0; i < len; i++) {
        sumL += s[2 * i]; sumR += s[2 * i + 1];
        if (abs(s[2 * i]) > peakL) peakL = abs(s[2 * i]);
        if (abs(s[2 * i + 1]) > peakR) peakR = abs(s[2 * i + 1]);
    }
    return buf;
}

static short pcm[44100];
static unsigned g_place = 0x80000;   /* HW2D as the game; argv[4] "sw" = FSOUND_2D (software) */
static void* MakeSample(short v)
{
    int i;
    for (i = 0; i < 44100; i++) pcm[i] = v;
    /* LOOP_NORMAL 2 | 16BITS 0x10 | MONO 0x20 | SIGNED 0x100 | LOADMEMORY 0x8000 | LOADRAW 0x10000 | HW2D 0x80000 */
    return FSOUND_Sample_Load(-1, (const char*)pcm, 0x2 | 0x10 | 0x20 | 0x100 | 0x8000 | 0x10000 | g_place, 0, sizeof pcm);
}

static int g_upd = 8;   /* FSOUND_Update + 30 ms sleeps per case (FMUPD=, FMCASES runs) */
static void* g_stream;  /* FMSRC=stream: the cases play this stream instead of s1 */
static void Run(const char* name, void* s1, int v1, int p1, void* s2, int v2, int p2, int master)
{
    int c1, c2 = -1, k;
    FSOUND_SetSFXMasterVolume(master);
    c1 = g_stream ? FSOUND_Stream_PlayEx(-1, g_stream, 0, 1) : FSOUND_PlaySoundEx(-1, s1, 0, 1);
    FSOUND_SetVolume(c1, v1); if (p1 != -2) FSOUND_SetPan(c1, p1); FSOUND_SetPaused(c1, 0);   /* pan -2: no SetPan */
    if (s2) { c2 = FSOUND_PlaySoundEx(-1, s2, 0, 1); FSOUND_SetVolume(c2, v2); FSOUND_SetPan(c2, p2); FSOUND_SetPaused(c2, 0); }
    for (k = 0; k < g_upd; k++) { FSOUND_Update(); Sleep(30); }   /* mixing follows the wall clock */
    if (!strcmp(name, "vol") && v1 == 255) printf("diag: sample %p ch %d playing %d pos %u dsp calls %d\n", s1, c1, FSOUND_IsPlaying(c1), FSOUND_GetCurrentPosition(c1), calls);
    printf("%s %d %d %d %d %d -> %.1f %.1f peak %d %d (n %d)\n", name, v1, p1, s2 ? v2 : -1, s2 ? p2 : -1, master,
           sumL / (nfr ? nfr : 1), sumR / (nfr ? nfr : 1), peakL, peakR, nfr);
    if (g_stream) FSOUND_Stream_Stop(g_stream); else FSOUND_StopSound(c1);
    if (c2 >= 0) FSOUND_StopSound(c2);
    for (k = 0; k < (g_upd + 1) / 2; k++) { FSOUND_Update(); Sleep(30); }
}

int main(int argc, char** argv)
{
    void *dsp, *quarter, *half, *full;
    int vols[] = { 255, 254, 200, 192, 128, 127, 100, 64, 47, 32, 16, 8, 2, 1 };
    int pans[] = { 0, 1, 32, 64, 96, 120, 127, 128, 129, 136, 160, 192, 224, 254, 255 };
    int i;
    g = LoadLibraryA(argc > 1 ? argv[1] : "fmod.dll");
    if (!g) { printf("no fmod.dll\n"); return 1; }
#define L(name, dec) name = (t_##name)GetProcAddress(g, "_" #name "@" #dec); if (!name) { printf("missing %s\n", #name); return 1; }
    L(FSOUND_SetOutput, 4) L(FSOUND_Init, 12) L(FSOUND_Close, 0) L(FSOUND_Update, 0) L(FSOUND_Sample_Load, 20)
    L(FSOUND_PlaySoundEx, 16) L(FSOUND_SetVolume, 8) L(FSOUND_SetPan, 8) L(FSOUND_SetPaused, 8)
    L(FSOUND_SetSFXMasterVolume, 4) L(FSOUND_SetSpeakerMode, 4) L(FSOUND_StopSound, 4) L(FSOUND_DSP_Create, 12)
    L(FSOUND_DSP_SetActive, 8) L(FSOUND_DSP_GetBufferLength, 0) L(FSOUND_GetMixer, 0) L(FSOUND_GetVersion, 0) L(FSOUND_IsPlaying, 4) L(FSOUND_GetCurrentPosition, 4) L(FSOUND_Stream_Open, 16) L(FSOUND_Stream_PlayEx, 16) L(FSOUND_Stream_Stop, 4)
    if (argc > 4 && !strcmp(argv[4], "sw")) g_place = 0x2000;
    printf("version %.2f, sample placement 0x%x\n", FSOUND_GetVersion(), g_place);
    if (!FSOUND_SetOutput(getenv("FMOUT") ? atoi(getenv("FMOUT")) : 12)) { printf("SetOutput failed\n"); return 1; }
    if (!FSOUND_Init(44100, 32, 0)) { printf("Init failed\n"); return 1; }
    if (getenv("FMSPK")) FSOUND_SetSpeakerMode(atoi(getenv("FMSPK")));   /* the game's 2 / 4 / 5 */
    else if (argc > 2) FSOUND_SetSpeakerMode(4);   /* the game sets stereo (4) when a race starts */
    printf("mixer %d, dsp buffer %d\n", FSOUND_GetMixer(), FSOUND_DSP_GetBufferLength());
    dsp = FSOUND_DSP_Create(Tap, argc > 3 ? atoi(argv[3]) : 1100, 0);
    printf("dsp %p\n", dsp);   /* after the clip-and-copy unit (1000): the 16-bit output */
    FSOUND_DSP_SetActive(dsp, 1);
    if (argc > 5 && !strcmp(argv[5], "st")) {   /* stereo sample / stream: L 8192, R 16384 */
        static short st[2 * 44100]; int k, i, c, pans[] = { -2, 128, 0, 255, 64, -1 };
        FILE* f; unsigned hdr[11]; void *smp, *stream;
        for (i = 0; i < 44100; i++) { st[2 * i] = 8192; st[2 * i + 1] = 16384; }
        smp = FSOUND_Sample_Load(-1, (const char*)st, 0x2 | 0x10 | 0x40 | 0x100 | 0x8000 | 0x10000 | g_place, 0, sizeof st);
        f = fopen("tone.wav", "wb");   /* RIFF header, 44100 Hz stereo 16-bit */
        hdr[0] = 0x46464952; hdr[1] = 36 + sizeof st; hdr[2] = 0x45564157; hdr[3] = 0x20746d66; hdr[4] = 16;
        hdr[5] = 1 | (2 << 16); hdr[6] = 44100; hdr[7] = 44100 * 4; hdr[8] = 4 | (16 << 16); hdr[9] = 0x61746164; hdr[10] = sizeof st;
        fwrite(hdr, 4, 11, f); fwrite(st, 1, sizeof st, f); fclose(f);
        stream = FSOUND_Stream_Open("tone.wav", 0x82002, 0, 0);
        printf("stereo sample %p stream %p\n", smp, stream);
        for (i = 0; i < 6; i++) {
            c = FSOUND_PlaySoundEx(-1, smp, 0, 1);
            if (pans[i] != -2) FSOUND_SetPan(c, pans[i]);
            FSOUND_SetPaused(c, 0);
            for (k = 0; k < 8; k++) { FSOUND_Update(); Sleep(30); }
            printf("stereo-sample pan %d -> %.1f %.1f\n", pans[i], sumL / nfr, sumR / nfr);
            FSOUND_StopSound(c); for (k = 0; k < 4; k++) { FSOUND_Update(); Sleep(30); }
        }
        { int m; void* mono = MakeSample(8192);
          c = FSOUND_PlaySoundEx(-1, mono, 0, 0); for (k = 0; k < 8; k++) { FSOUND_Update(); Sleep(30); }
          printf("mono-sample default pan / volume -> %.1f %.1f\n", sumL / nfr, sumR / nfr);
          FSOUND_StopSound(c); for (k = 0; k < 4; k++) { FSOUND_Update(); Sleep(30); } (void)m; }
        for (i = 0; stream && i < 6; i++) {
            c = FSOUND_Stream_PlayEx(-1, stream, 0, 1);
            if (pans[i] != -2) FSOUND_SetPan(c, pans[i]);
            FSOUND_SetPaused(c, 0);
            for (k = 0; k < 8; k++) { FSOUND_Update(); Sleep(30); }
            printf("stream pan %d -> %.1f %.1f\n", pans[i], sumL / nfr, sumR / nfr);
            FSOUND_Stream_Stop(stream); for (k = 0; k < 4; k++) { FSOUND_Update(); Sleep(30); }
        }
        FSOUND_Close(); return 0;
    }
    if (argc > 5) {   /* diag: per-update calls / position / peak */
        int k, c; void* t = MakeSample(8192);
        c = FSOUND_PlaySoundEx(-1, t, 0, 0); FSOUND_SetVolume(c, 255); FSOUND_SetPan(c, 128);
        for (k = 0; k < 30; k++) { FSOUND_Update(); if (argv[5][0] == 's') Sleep(30);
            printf("upd %d calls %d pos %u playing %d peak %d %d\n", k, calls, FSOUND_GetCurrentPosition(c), FSOUND_IsPlaying(c), peakL, peakR); }
        FSOUND_Close(); return 0;
    }
    if (getenv("FMCASES")) {
        FILE* f = fopen(getenv("FMCASES"), "r"); int v, p, m;
        if (!f) { printf("no %s\n", getenv("FMCASES")); return 1; }
        full = MakeSample(32767);
        if (getenv("FMSRC") && !strcmp(getenv("FMSRC"), "stereo")) {   /* a full-scale stereo sample (both sides) */
            static short st[2 * 44100]; int i;
            for (i = 0; i < 2 * 44100; i++) st[i] = 32767;
            full = FSOUND_Sample_Load(-1, (const char*)st, 0x2 | 0x10 | 0x40 | 0x100 | 0x8000 | 0x10000 | g_place, 0, sizeof st);
        } else if (getenv("FMSRC") && !strcmp(getenv("FMSRC"), "stream")) {   /* a full-scale stereo stream, the game's mode */
            static short st[2 * 44100]; unsigned hdr[11]; int i; FILE* w = fopen("full.wav", "wb");
            for (i = 0; i < 2 * 44100; i++) st[i] = 32767;
            hdr[0] = 0x46464952; hdr[1] = 36 + sizeof st; hdr[2] = 0x45564157; hdr[3] = 0x20746d66; hdr[4] = 16;
            hdr[5] = 1 | (2 << 16); hdr[6] = 44100; hdr[7] = 44100 * 4; hdr[8] = 4 | (16 << 16); hdr[9] = 0x61746164; hdr[10] = sizeof st;
            fwrite(hdr, 4, 11, w); fwrite(st, 1, sizeof st, w); fclose(w);
            g_stream = FSOUND_Stream_Open("full.wav", 0x82002, 0, 0);
            if (!g_stream) { printf("no stream\n"); return 1; }
        }
        printf("source %s, speaker mode %s\n", getenv("FMSRC") ? getenv("FMSRC") : "mono", getenv("FMSPK") ? getenv("FMSPK") : "-");
        if (getenv("FMUPD")) g_upd = atoi(getenv("FMUPD"));
        setvbuf(stdout, 0, _IONBF, 0);
        while (fscanf(f, "%d %d %d", &v, &p, &m) == 3) Run("case", full, v, p, 0, 0, 0, m);
        fclose(f); FSOUND_Close(); return 0;
    }
    quarter = MakeSample(8192); half = MakeSample(16384); full = MakeSample(32767);
    for (i = 0; i < (int)(sizeof vols / sizeof *vols); i++) Run("vol", quarter, vols[i], 128, 0, 0, 0, 255);
    for (i = 0; i < (int)(sizeof pans / sizeof *pans); i++) Run("pan", quarter, 255, pans[i], 0, 0, 0, 255);
    Run("stereopan", quarter, 255, -1, 0, 0, 0, 255);
    Run("master", quarter, 255, 128, 0, 0, 0, 128);
    Run("master", quarter, 128, 128, 0, 0, 0, 128);
    Run("full", full, 255, 128, 0, 0, 0, 255);
    Run("full", full, 255, 0, 0, 0, 0, 255);
    Run("two", half, 255, 128, half, 255, 128, 255);
    Run("two", full, 255, 128, full, 255, 128, 255);
    Run("two", half, 255, 0, half, 255, 255, 255);
    Run("two", quarter, 100, 128, quarter, 100, 128, 255);
    { int fv[] = { 255, 128, 47, 16 }; int fp[] = { 0, 64, 128, 192, 255 }; int a, b;
      for (a = 0; a < 4; a++) for (b = 0; b < 5; b++) Run("grid", full, fv[a], fp[b], 0, 0, 0, 255); }
    for (i = 0; i < 256; i += 1) Run("panall", full, 255, i, 0, 0, 0, 255);
    for (i = 0; i < 256; i += 1) Run("volall", full, i, 128, 0, 0, 0, 255);
    FSOUND_Close();
    return 0;
}
