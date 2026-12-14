// mixcheck.cpp: every "case vol pan -1 -1 master -> L R" line fmodref.exe measured
// (FMCASES=), played through audio::Mixer: a full-scale DC sample (32767 / 32768, as Pcm.cpp converts it), stats on,
// the gain the mixer applied measured from its sums of squares, against FMOD 3.75's integer gain recovered from its
// int16 output (the one G with floor(32767 * G / 256) == output). --stereo: a stereo source (FMSRC=stereo / stream
// runs), --mono: FSOUND_SPEAKERMODE_MONO (FMSPK=2 runs). Exit 0 when every point is on FMOD's step.
//   g++ -std=c++17 -O2 -I enhancements -o mixcheck enhancements/audio/reference/mixcheck.cpp enhancements/audio/Mixer.cpp
//   ./mixcheck fmodref_cases.txt; ./mixcheck --stereo stereo.txt; ./mixcheck --mono spk2.txt
#include "audio/Mixer.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace pmr::enh;
static int StepsOf(int out) { int g = (out * 256 + 32766) / 32767; return 32767 * g / 256 == out ? g : -1; }
int main(int argc, char** argv)
{
    bool mono = false, stereo = false;
    long n = 0, stepDiff = 0, unread = 0; double worst = 0;
    std::vector<float> dc(2 * 4096, 32767.0f / 32768.0f), out(2 * 1024);
    for (int a = 1; a < argc; a++) {
        if (!strcmp(argv[a], "--mono")) { mono = true; continue; }
        if (!strcmp(argv[a], "--stereo")) { stereo = true; continue; }
        FILE* f = fopen(argv[a], "r"); char line[512]; long fn = 0, fd = 0;
        while (f && fgets(line, sizeof line, f)) {
            int v, p, m; double L, R;
            if (sscanf(line, "case %d %d -1 -1 %d -> %lf %lf", &v, &p, &m, &L, &R) != 5) continue;
            int gl = StepsOf((int)L), gr = StepsOf((int)R);
            if (gl < 0 || gr < 0) { unread++; continue; }
            audio::Mixer mx; mx.Init(44100, 1); mx.SetMasterVolume(m); mx.SetMono(mono); mx.EnableStats(true);
            mx.Start(0, new audio::BufferSource(dc.data(), 4096, stereo ? 2 : 1, audio::LoopMode::Normal, 0, 0), true,
                     44100, v, p == -2 ? (stereo ? -1 : 128) : p, false);   // -2: FMOD's default pan
            mx.Mix(out.data(), 1024);
            audio::VoiceStats st = mx.TakeStats(0);
            double ml = std::sqrt(st.out[0] / st.in[0]), mr = std::sqrt(st.out[1] / st.in[1]);
            double e = std::fmax(std::fabs(ml - gl / 256.0), std::fabs(mr - gr / 256.0));
            if (e > worst) worst = e;
            if (std::lround(ml * 256) != gl || std::lround(mr * 256) != gr) {
                if (fd < 5) printf("  %s: vol %d pan %d master %d: mixer %.4f %.4f, FMOD %d %d\n", argv[a], v, p, m, ml * 256, mr * 256, gl, gr);
                fd++;
            }
            fn++;
        }
        if (f) fclose(f);
        printf("%s: %ld points, %ld with another gain step than FMOD's\n", argv[a], fn, fd);
        n += fn; stepDiff += fd;
    }
    printf("all: %ld points, %ld differ by a step, %ld unreadable outputs; max |mixer gain - FMOD gain| %.3g\n", n, stepDiff, unread, worst);
    return stepDiff || unread ? 1 : 0;
}
