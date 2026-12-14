// Resolution list and parsing for the Options menu and Settings.ini.
//
// Settings.ini [Display Settings] "Resolution = W X H" is read by LoadDisplaySettings_47C950
// (0x0047C950; the reader upper-cases the file, so "1280 x 720" arrives as "1280 X 720").
// The command line "-s WxH" (ParseCommandLine_47C7F0, 0x0047C7F0) only accepts the 9 modes of the
// table at 0x0050B3C8; the enhanced build accepts any size.
#pragma once

#include <string>
#include <vector>

namespace pmr { namespace enh {

struct Resolution
{
    int width = 0;
    int height = 0;
    bool operator==(const Resolution& o) const { return width == o.width && height == o.height; }
};

// "1280 X 720", "1280x720", "1280 x 720" -> {1280, 720}; false on anything else.
bool ParseResolution(const std::string& text, Resolution* out);
// The game's own spelling: "1280 X 720".
std::string FormatResolution(const Resolution& r);

// Short label for an aspect: "4:3", "16:9", "16:10", "21:9", "32:9", or "W:H" reduced.
std::string AspectLabel(int width, int height);

// Common sizes (4:3 to 32:9) not larger than maxW x maxH, merged with the display's own modes,
// sorted by width then height, without duplicates. Modes narrower than 640 or lower than 480 (the game's own
// 640 x 480 layout; displays list 320 x 200, 640 x 400, 720 x 400 ...) are left out, unless no
// mode is at least 640 x 480: then the largest one stays, so the list is never empty.
const int kMinListedWidth = 640;
const int kMinListedHeight = 480;
std::vector<Resolution> BuildResolutionList(const std::vector<Resolution>& displayModes, int maxW, int maxH);

} }
