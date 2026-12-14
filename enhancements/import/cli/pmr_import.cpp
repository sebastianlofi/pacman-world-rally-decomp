// Command-line front end of the importer (the same pipeline as the setup screen), for headless
// use and testing:
//   pmr_import identify <path>...                 what each source is and what it unlocks
//   pmr_import import <user-data-dir> <path>...   imports into <user-data-dir> (game/, content/)
//   pmr_import status <user-data-dir>             the manifest and the first-launch decision
//   pmr_import glyphs <user-data-dir>             rebuilds glyphs/ from the imported data
//   pmr_import reconvert <user-data-dir>          converts what is pending, as the game does at
//                                                 start (e.g. the intro movie once FFmpeg is there)
#include "import/Importer.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace pmr::enh;
using namespace pmr::enh::import;

namespace {

void PrintReport(const SourceReport& r)
{
    std::printf("%s\n  %s\n", r.path.c_str(), r.summary.c_str());
    if (!r.error.empty())
        return;
    std::printf("  platform %s, %s (%s)%s%s, release %s\n", PlatformName(r.platform), SourceFormName(r.form), r.container.c_str(),
                r.root.empty() ? "" : ", in ", r.root.c_str(), r.release ? r.release->id : "-");
    for (ContentItem i : r.unlocks)
        std::printf("  + %s\n", ContentItemTitle(i));
    for (const std::string& m : r.missing)
        std::printf("  missing: %s\n", m.c_str());
    for (const std::string& m : r.sizeDiffers)
        std::printf("  size differs: %s\n", m.c_str());
}

void PrintManifest(const Manifest& m)
{
    for (int i = 0; i < kContentItemCount; i++) {
        ContentItem it = (ContentItem)i;
        std::string note = m.Note(it);
        std::printf("  %-22s %-18s %s\n", ContentItemKey(it), ItemStatusKey(m.content.Status(it)), note.c_str());
    }
    for (const Manifest::SourceRecord& s : m.sources)
        std::printf("  source %s: %s (%s, %s, %zu files)\n", PlatformKey(s.platform), s.release.c_str(), s.container.c_str(),
                    s.verification.c_str(), s.files.size());
}

class ConsoleObserver : public ImportObserver
{
public:
    void OnProgress(uint64_t done, uint64_t total, const std::string&) override
    {
        int pct = total ? (int)(done * 100 / total) : 100;
        if (pct != m_last) {
            m_last = pct;
            std::fprintf(stderr, "\r%3d%%", pct);
        }
    }
private:
    int m_last = -1;
};

}

int main(int argc, char** argv)
{
    if (argc >= 3 && !std::strcmp(argv[1], "identify")) {
        int bad = 0;
        for (int i = 2; i < argc; i++) {
            SourceReport r = Identify(argv[i]);
            PrintReport(r);
            bad += r.Usable() ? 0 : 1;
        }
        return bad ? 1 : 0;
    }
    if (argc >= 4 && !std::strcmp(argv[1], "import")) {
        ImportPaths paths{ argv[2] };
        std::vector<SourceReport> src;
        for (int i = 3; i < argc; i++) {
            src.push_back(Identify(argv[i]));
            PrintReport(src.back());
        }
        ConsoleObserver obs;
        ImportResult r = RunImport(paths, src, &obs);
        std::fprintf(stderr, "\n");
        for (const std::string& w : r.warnings)
            std::printf("warning: %s\n", w.c_str());
        if (!r.ok) {
            std::printf("error: %s\n", r.error.c_str());
            return 1;
        }
        PrintManifest(r.manifest);
        return 0;
    }
    if (argc == 3 && !std::strcmp(argv[1], "status")) {
        ImportPaths paths{ argv[2] };
        LaunchDecision d = DecideLaunch(paths);
        std::printf("launch: %s%s%s\n", d.action == LaunchAction::Game ? "game" : "setup", d.reason.empty() ? "" : " - ", d.reason.c_str());
        PrintManifest(d.manifest);
        return 0;
    }
    if (argc == 3 && !std::strcmp(argv[1], "glyphs")) {
        ImportPaths paths{ argv[2] };
        Manifest m;
        if (!m.Load(paths.ManifestPath())) {
            std::fprintf(stderr, "no manifest in %s\n", argv[2]);
            return 1;
        }
        std::string err;
        int n = 0;
        if (!RebuildGlyphs(paths, m, &err, &n)) {
            std::printf("error: %s\n", err.c_str());
            return 1;
        }
        std::printf("%d glyphs written to %s\n", n, paths.GlyphsDir().c_str());
        return 0;
    }
    if (argc == 3 && !std::strcmp(argv[1], "reconvert")) {
        ImportPaths paths{ argv[2] };
        Manifest m;
        if (!m.Load(paths.ManifestPath())) {
            std::fprintf(stderr, "no manifest in %s\n", argv[2]);
            return 1;
        }
        std::vector<std::string> warnings;
        bool changed = ReconvertPending(paths, m, &warnings);
        for (const std::string& w : warnings)
            std::printf("warning: %s\n", w.c_str());
        if (changed && !m.Save(paths.ManifestPath())) {
            std::fprintf(stderr, "cannot write %s\n", paths.ManifestPath().c_str());
            return 1;
        }
        std::printf("%s\n", changed ? "manifest updated" : "nothing changed");
        PrintManifest(m);
        return 0;
    }
    std::fprintf(stderr, "usage:\n  pmr_import identify <path>...\n  pmr_import import <user-data-dir> <path>...\n  pmr_import status <user-data-dir>\n"
                         "  pmr_import glyphs <user-data-dir>\n  pmr_import reconvert <user-data-dir>\n");
    return 2;
}
