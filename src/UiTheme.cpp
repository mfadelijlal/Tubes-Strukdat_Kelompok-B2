#include "UiTheme.hpp"

#include <fstream>
#include <string>
#include <vector>

AppFonts gFonts;

namespace {

bool fileExists(const std::string& path) {
    std::ifstream file(path);
    return file.good();
}

const ImWchar* glyphRanges() {
    static ImVector<ImWchar> ranges;

    if (ranges.empty()) {
        ImFontGlyphRangesBuilder builder;
        builder.AddRanges(ImGui::GetIO().Fonts->GetGlyphRangesDefault());
        builder.AddText(
            u8"↑↓←→★✦✧●○█▀▄╾━╤╦︻デ◉☠₿─│┏┛＾·×…"
        );
        builder.BuildRanges(&ranges);
    }

    return ranges.Data;
}

ImFont* loadFont(const std::vector<std::string>& candidates) {
    ImGuiIO& io = ImGui::GetIO();

    for (const std::string& path : candidates) {
        if (fileExists(path))
            return io.Fonts->AddFontFromFileTTF(
                path.c_str(), 16.0f, nullptr, glyphRanges());
    }

    return nullptr;
}

void applyStyle() {
    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowPadding = ImVec2(0, 0);
    style.FramePadding = ImVec2(0, 0);
    style.ItemSpacing = ImVec2(0, 0);
    style.ItemInnerSpacing = ImVec2(0, 0);

    style.WindowRounding = 0.0f;
    style.FrameRounding = 0.0f;
    style.PopupRounding = 0.0f;
    style.GrabRounding = 0.0f;

    style.WindowBorderSize = 0.0f;
    style.FrameBorderSize = 0.0f;
    style.PopupBorderSize = 0.0f;

    style.ScrollbarSize = 0.0f;
}
}

namespace UiTheme {

void init() {
    applyStyle();

    const std::string dejavu = "/usr/share/fonts/truetype/dejavu/";
    const std::string lato = "/usr/share/fonts/truetype/lato/";
    const std::string liberation = "/usr/share/fonts/truetype/liberation/";

    gFonts.body = loadFont({
        dejavu + "DejaVuSans.ttf",
        lato + "Lato-Regular.ttf",
        liberation + "LiberationSans-Regular.ttf"
    });

    gFonts.bodyBold = loadFont({
        dejavu + "DejaVuSans-Bold.ttf",
        lato + "Lato-Bold.ttf",
        liberation + "LiberationSans-Bold.ttf"
    });

    gFonts.serif = loadFont({
        dejavu + "DejaVuSerif-Bold.ttf",
        liberation + "LiberationSerif-Bold.ttf"
    });

    gFonts.mono = loadFont({
        dejavu + "DejaVuSansMono.ttf",
        liberation + "LiberationMono-Regular.ttf"
    });

    if (!gFonts.body)
        gFonts.body = ImGui::GetIO().Fonts->AddFontDefault();

    if (!gFonts.bodyBold)
        gFonts.bodyBold = gFonts.body;

    if (!gFonts.serif)
        gFonts.serif = gFonts.bodyBold;

    if (!gFonts.mono)
        gFonts.mono = gFonts.body;
}

}
