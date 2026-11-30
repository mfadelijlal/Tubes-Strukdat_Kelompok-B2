#include "WebUi.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "imgui.h"

#include "AppState.hpp"
#include "Dictionary.hpp"
#include "EggEvents.hpp"
#include "RedBlackTree.hpp"
#include "TextUtils.hpp"
#include "UiTheme.hpp"

namespace {

constexpr float kSearchHeight = 66.0f;
constexpr float kPageWidth = 760.0f;
constexpr float kCardPadding = 24.0f;
constexpr float kCardGap = 24.0f;


float clampf(float value, float low, float high) {
    return value < low ? low : (value > high ? high : value);
}

constexpr ImU32 kGlitchRed = IM_COL32(255, 23, 77, 255);
constexpr ImU32 kGlitchBlue = IM_COL32(22, 186, 255, 255);

int stepIndex(double elapsed, double interval, int count) {
    if (interval <= 0.0 || count <= 0)
        return 0;

    int index = static_cast<int>(std::floor(elapsed / interval)) % count;
    return index < 0 ? index + count : index;
}

float stepped(double elapsed, const float* values, int count, double interval) {
    return values[stepIndex(elapsed, interval, count)];
}

ImVec2 calcText(ImFont* font, float size, const std::string& text, float wrap = 0.0f) {
    return font->CalcTextSizeA(size, 1e30f, wrap, text.c_str());
}

void drawText(
    ImDrawList* draw,
    ImFont* font,
    float size,
    ImVec2 pos,
    ImU32 color,
    const std::string& text,
    float wrap = 0.0f
) {
    draw->AddText(font, size, pos, color, text.c_str(), nullptr, wrap);
}

void drawTextCentered(
    ImDrawList* draw,
    ImFont* font,
    float size,
    float centerX,
    float y,
    ImU32 color,
    const std::string& text
) {
    ImVec2 sizeText = calcText(font, size, text);
    drawText(draw, font, size, ImVec2(centerX - sizeText.x * 0.5f, y), color, text);
}

void drawTextSpaced(
    ImDrawList* draw,
    ImFont* font,
    float size,
    ImVec2 pos,
    ImU32 color,
    const std::string& text,
    float spacing
) {
    float x = pos.x;

    for (char c : text) {
        std::string glyph(1, c);
        drawText(draw, font, size, ImVec2(x, pos.y), color, glyph);
        x += calcText(font, size, glyph).x + spacing;
    }
}

void drawTextSpacedCentered(
    ImDrawList* draw,
    ImFont* font,
    float size,
    float centerX,
    float y,
    ImU32 color,
    const std::string& text,
    float spacing
) {
    float width = calcText(font, size, text).x;
    width += spacing * static_cast<float>(text.empty() ? 0 : text.size() - 1);
    drawTextSpaced(draw, font, size, ImVec2(centerX - width * 0.5f, y), color, text, spacing);
}

std::vector<std::string> wrapWords(
    ImFont* font,
    float size,
    const std::string& text,
    float maxWidth
) {
    std::vector<std::string> lines;
    std::string current;
    size_t index = 0;

    while (index < text.size()) {
        if (text[index] == '\n') {
            lines.push_back(current);
            current.clear();
            ++index;
            continue;
        }

        size_t space = text.find(' ', index);
        std::string word = text.substr(
            index,
            (space == std::string::npos ? text.size() : space) - index
        );

        std::string candidate = current.empty() ? word : current + " " + word;

        if (!current.empty() && calcText(font, size, candidate).x > maxWidth) {
            lines.push_back(current);
            current = word;
        }
        else {
            current = candidate;
        }

        if (space == std::string::npos)
            break;

        index = space + 1;
    }

    lines.push_back(current);
    return lines;
}

std::string capitalizeWords(const std::string& text) {
    std::string out = text;
    bool startOfWord = true;

    for (char& c : out) {
        unsigned char uc = static_cast<unsigned char>(c);

        if (startOfWord && std::isalpha(uc))
            c = static_cast<char>(std::toupper(uc));

        startOfWord = std::isspace(uc) != 0;
    }

    return out;
}

std::string formatRupiah(long long amount) {
    std::string digits = std::to_string(amount);
    std::string out;

    int count = 0;

    for (int i = static_cast<int>(digits.size()) - 1; i >= 0; --i) {
        out.push_back(digits[static_cast<size_t>(i)]);
        ++count;

        if (count % 3 == 0 && i > 0)
            out.push_back('.');
    }

    std::reverse(out.begin(), out.end());
    return "Rp" + out;
}

void drawShadowPanel(
    ImDrawList* draw,
    ImVec2 min,
    ImVec2 max,
    float rounding,
    ImVec2 shadowOffset,
    ImU32 shadowColor,
    ImU32 fill,
    ImU32 border,
    float borderThickness
) {
    draw->AddRectFilled(
        ImVec2(min.x + shadowOffset.x, min.y + shadowOffset.y),
        ImVec2(max.x + shadowOffset.x, max.y + shadowOffset.y),
        shadowColor,
        rounding
    );

    draw->AddRectFilled(min, max, fill, rounding);

    if (borderThickness > 0.0f)
        draw->AddRect(min, max, border, rounding, borderThickness);
}


void performSearch(const std::string& raw, RedBlackTree& tree) {
    std::string key = lowercase(trim(raw));

    if (key.empty())
        return;

    hasSearched = true;

    if (const char* secret = secretEggType(key)) {
        resultTitle = "Secret unlocked!";
        resultIngredients = "Easter egg rahasia: " + key;
        resultSteps = "Kamu menemukan event tersembunyi di dalam kamus.";
        triggerEgg(secret);
        return;
    }

    std::string meaning;
    EasterEgg* gimmick = nullptr;

    if (tree.search(key, meaning, gimmick)) {
        resultTitle = key;
        resultIngredients = "Arti: " + meaning;
        resultSteps = "Istilah ini umum digunakan dalam permainan dan esports.";
    }
    else {
        resultTitle = "Istilah tidak ditemukan";
        resultIngredients = "Coba istilah lain";
        resultSteps = "Tidak ada istilah gaming dengan kata \"" + raw + "\".";
    }
}

bool drawSearchBox(ImVec2 pos, float width, char* buffer, size_t bufferSize, RedBlackTree& tree) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 max(pos.x + width, pos.y + kSearchHeight);

    drawShadowPanel(
        draw, pos, max, 18.0f, ImVec2(8.0f, 8.0f),
        UiColor::shadow, UiColor::searchBg, UiColor::lineStrong, 2.0f
    );

    float iconX = pos.x + 6.0f + 21.0f;
    float iconY = pos.y + kSearchHeight * 0.5f;
    draw->AddCircle(ImVec2(iconX - 2.0f, iconY - 2.0f), 8.0f, UiColor::iconGray, 0, 2.0f);
    draw->AddLine(
        ImVec2(iconX + 4.0f, iconY + 4.0f),
        ImVec2(iconX + 9.0f, iconY + 9.0f),
        UiColor::iconGray,
        2.0f
    );

    ImGui::PushFont(gFonts.bodyBold, 14.0f);
    const std::string buttonLabel = "Cari istilah";
    float buttonWidth = calcText(gFonts.bodyBold, 14.0f, buttonLabel).x + 36.0f;
    ImGui::PopFont();

    buttonWidth = std::max(buttonWidth, 108.0f);

    float inputX = pos.x + 6.0f + 42.0f + 8.0f;
    float inputY = pos.y + 7.0f;
    float inputHeight = 52.0f;
    float buttonX = max.x - 6.0f - buttonWidth;
    float inputWidth = buttonX - 8.0f - inputX;

    ImGui::SetCursorScreenPos(ImVec2(inputX, inputY));
    ImGui::SetNextItemWidth(inputWidth);

    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, IM_COL32(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, IM_COL32(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_Text, UiColor::ink);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, UiColor::muted);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6.0f, 18.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
    ImGui::PushFont(gFonts.bodyBold, 16.0f);

    bool submitted = ImGui::InputTextWithHint(
        "##searchInput",
        "Cari istilah gaming atau esports...",
        buffer,
        bufferSize,
        ImGuiInputTextFlags_EnterReturnsTrue
    );

    ImGui::PopFont();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(6);

    ImGui::SetCursorScreenPos(ImVec2(buttonX, inputY));
    bool clicked = ImGui::InvisibleButton(
        "##searchButton",
        ImVec2(buttonWidth, inputHeight)
    );
    bool hovered = ImGui::IsItemHovered();

    draw->AddRectFilled(
        ImVec2(buttonX + 4.0f, inputY + 4.0f),
        ImVec2(buttonX + buttonWidth + 4.0f, inputY + inputHeight + 4.0f),
        UiColor::pinkShadow,
        4.0f
    );
    draw->AddRectFilled(
        ImVec2(buttonX, inputY),
        ImVec2(buttonX + buttonWidth, inputY + inputHeight),
        hovered ? UiColor::pinkHover : UiColor::pink,
        4.0f
    );

    ImGui::PushFont(gFonts.bodyBold, 14.0f);
    drawTextCentered(
        draw, gFonts.bodyBold, 14.0f,
        buttonX + buttonWidth * 0.5f,
        inputY + (inputHeight - calcText(gFonts.bodyBold, 14.0f, buttonLabel).y) * 0.5f,
        UiColor::white, buttonLabel
    );
    ImGui::PopFont();

    if (submitted || clicked)
        performSearch(buffer, tree);

    return submitted || clicked;
}

void drawResultCard(ImVec2 pos, float width) {
    ImDrawList* draw = ImGui::GetWindowDrawList();

    float pad = kCardPadding;
    float contentWidth = width - pad * 2.0f;
    float ingredientsTextWidth = contentWidth - 32.0f - 3.0f;

    std::string title = capitalizeWords(resultTitle);

    ImVec2 kickerSize = calcText(gFonts.bodyBold, 10.0f, "HASIL PENCARIAN");
    ImVec2 titleSize = calcText(gFonts.serif, 26.0f, title);
    ImVec2 ingredientsSize = calcText(gFonts.body, 16.0f, resultIngredients, ingredientsTextWidth);
    ImVec2 stepsSize = calcText(gFonts.body, 16.0f, resultSteps, contentWidth);

    float ingredientsHeight = 28.0f + ingredientsSize.y;
    float headerHeight = pad + kickerSize.y + 7.0f + titleSize.y + 14.0f;
    float bodyHeight = 18.0f + ingredientsHeight + 14.0f + stepsSize.y;
    float cardHeight = headerHeight + bodyHeight + pad;

    ImVec2 max(pos.x + width, pos.y + cardHeight);

    drawShadowPanel(
        draw, pos, max, 12.0f, ImVec2(6.0f, 6.0f),
        UiColor::shadow, UiColor::paper, UiColor::line, 1.0f
    );

    float y = pos.y + pad;

    drawTextSpaced(
        draw, gFonts.bodyBold, 10.0f,
        ImVec2(pos.x + pad, y),
        UiColor::muted, "HASIL PENCARIAN", 1.5f
    );
    y += kickerSize.y + 7.0f;

    drawText(draw, gFonts.serif, 26.0f, ImVec2(pos.x + pad, y), UiColor::ink, title);
    y += titleSize.y + 14.0f;

    draw->AddLine(
        ImVec2(pos.x + pad, y),
        ImVec2(pos.x + width - pad, y),
        UiColor::line,
        1.0f
    );

    y += 18.0f;

    ImVec2 ingredientsMin(pos.x + pad, y);
    ImVec2 ingredientsMax(pos.x + pad + contentWidth, y + ingredientsHeight);

    draw->AddRectFilled(ingredientsMin, ingredientsMax, UiColor::paperDark);
    draw->AddRectFilled(
        ingredientsMin,
        ImVec2(ingredientsMin.x + 3.0f, ingredientsMax.y),
        UiColor::green
    );

    drawText(
        draw, gFonts.body, 16.0f,
        ImVec2(ingredientsMin.x + 3.0f + 16.0f, ingredientsMin.y + 14.0f),
        UiColor::ink, resultIngredients, ingredientsTextWidth
    );

    y += ingredientsHeight + 14.0f;

    drawText(draw, gFonts.body, 16.0f, ImVec2(pos.x + pad, y), UiColor::soft, resultSteps, contentWidth);
}

void drawBackground(ImVec2 size) {
    ImDrawList* draw = ImGui::GetWindowDrawList();

    draw->AddRectFilledMultiColor(
        ImVec2(0, 0), size,
        UiColor::bgTop, UiColor::bgTop,
        UiColor::bgBottom, UiColor::bgBottom
    );

    for (float y = 0.0f; y < size.y; y += 26.0f)
        draw->AddLine(ImVec2(0, y), ImVec2(size.x, y), UiColor::scanline, 1.0f);
}

void drawSearchPage(RedBlackTree& tree) {
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 size = io.DisplaySize;

    float width = std::min(kPageWidth, size.x - 48.0f);
    float x = (size.x - width) * 0.5f;
    float top;

    if (!hasSearched)
        top = (size.y - kSearchHeight) * 0.5f;
    else
        top = clampf(size.y * 0.12f, 36.0f, 96.0f);

    static char searchBuffer[256] = "";
    drawSearchBox(ImVec2(x, top), width, searchBuffer, sizeof(searchBuffer), tree);

    if (!statusMessage.empty()) {
        ImGui::PushFont(gFonts.body, 13.0f);
        drawTextCentered(
            ImGui::GetWindowDrawList(), gFonts.body, 13.0f,
            size.x * 0.5f, top + kSearchHeight + 10.0f,
            UiColor::dangerSoft, statusMessage
        );
        ImGui::PopFont();
    }

    if (hasSearched) {
        float cardTop = top + kSearchHeight + kCardGap;
        drawResultCard(ImVec2(x, cardTop), width);
    }
}


ImU32 accentColor() {
    if (eggType == "defeat" || eggType == "boss")
        return UiColor::danger;
    if (eggType == "respawn")
        return UiColor::pink;
    if (eggType == "reflex")
        return UiColor::yellow;
    return UiColor::green;
}

ImU32 titleColor() {
    if (eggType == "defeat" || eggType == "boss")
        return UiColor::danger;
    if (eggType == "toxic")
        return UiColor::green;
    if (eggType == "glitch")
        return UiColor::white;
    return UiColor::pink;
}

ImU32 kickerColor() {
    return eggType == "defeat" ? UiColor::danger : UiColor::green;
}

void drawMultilineCentered(
    ImDrawList* draw,
    ImFont* font,
    float size,
    float centerX,
    float y,
    ImU32 color,
    const std::string& text
) {
    std::string line;
    float lineHeight = calcText(font, size, "Ag").y;

    for (size_t i = 0; i <= text.size(); ++i) {
        if (i == text.size() || text[i] == '\n') {
            if (!line.empty()) {
                drawTextCentered(draw, font, size, centerX + 1.0f, y + 1.0f,
                    IM_COL32(255, 230, 109, 45), line);
                drawTextCentered(draw, font, size, centerX, y, color, line);
            }
            line.clear();
            y += lineHeight;
        }
        else {
            line.push_back(text[i]);
        }
    }
}

void drawStage(ImVec2 pos, ImVec2 size, double elapsed, bool fullscreen) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 max(pos.x + size.x, pos.y + size.y);

    if (fullscreen) {
        if (eggType == "headshot") {
            draw->AddRectFilled(pos, max, IM_COL32(8, 8, 17, 255));
        }
        else if (eggType == "ultimate") {
            draw->AddCircleFilled(
                ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.55f),
                std::min(size.x, size.y) * 0.34f,
                IM_COL32(87, 60, 22, 90)
            );
        }
        else if (eggType == "lootbox") {
            ImU32 glow = (lootRoll == 0)
                ? IM_COL32(81, 81, 92, 90)
                : IM_COL32(155, 116, 18, 90);
            draw->AddCircleFilled(
                ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f),
                std::min(size.x, size.y) * 0.30f,
                glow
            );
        }
    }
    else {
        draw->AddRectFilled(pos, max, UiColor::stageBg);
        draw->AddRect(pos, max, UiColor::lineStrong, 0.0f, 1.0f);
    }

    float cx = pos.x + size.x * 0.5f;
    float cy = pos.y + size.y * 0.5f;

    if (eggType == "headshot") {
        float radius = std::min(size.x, size.y) * 0.36f;
        float sway = (elapsed < 1.0)
            ? std::sin(static_cast<float>(elapsed) * 3.14159f) * 26.0f
            : 0.0f;
        ImVec2 scopeCenter(cx + sway, cy);

        draw->AddCircle(scopeCenter, radius, IM_COL32(255, 255, 255, 60), 0, 1.0f);
        draw->AddCircle(scopeCenter, radius * 0.18f, UiColor::ink, 0, 2.0f);
        draw->AddLine(ImVec2(scopeCenter.x - radius, cy), ImVec2(scopeCenter.x + radius, cy),
            IM_COL32(255, 255, 255, 70), 1.0f);
        draw->AddLine(ImVec2(cx, cy - radius), ImVec2(cx, cy + radius),
            IM_COL32(255, 255, 255, 70), 1.0f);
        draw->AddCircleFilled(scopeCenter, 4.0f, UiColor::danger);

        if (elapsed >= 1.9) {
            float grow = clampf(static_cast<float>((elapsed - 1.9) / 0.5), 0.0f, 1.0f);
            float textSize = 44.0f * (1.2f - 0.35f * grow);
            drawTextCentered(draw, gFonts.bodyBold, textSize, cx, max.y - 80.0f, UiColor::danger, "HEADSHOT!");
        }

        if (elapsed > 1.78 && elapsed < 1.98) {
            float alpha = (elapsed < 1.88)
                ? 0.95f
                : 0.95f * (1.0f - static_cast<float>((elapsed - 1.88) / 0.1));
            draw->AddRectFilled(pos, max, IM_COL32(255, 255, 255, static_cast<int>(alpha * 255.0f)));
        }
    }
    else if (eggType == "ultimate") {
        drawTextCentered(draw, gFonts.mono, 46.0f, cx, pos.y + 42.0f, UiColor::yellow, u8"▲");

        float barWidth = size.x * 0.8f;
        float barX = pos.x + size.x * 0.1f;
        float barY = max.y - 52.0f;
        float fill = clampf(static_cast<float>(elapsed / 1.5), 0.0f, 1.0f);

        draw->AddRect(ImVec2(barX, barY), ImVec2(barX + barWidth, barY + 18.0f), UiColor::yellow, 0.0f, 2.0f);
        draw->AddRectFilled(
            ImVec2(barX + 2.0f, barY + 2.0f),
            ImVec2(barX + 2.0f + (barWidth - 4.0f) * fill, barY + 16.0f),
            UiColor::yellow);

        if (elapsed >= 1.5 && elapsed <= 2.2) {
            draw->AddRectFilled(ImVec2(pos.x, cy - 2.0f), ImVec2(max.x, cy + 2.0f), IM_COL32(255, 255, 255, 220));
            draw->AddRectFilled(ImVec2(pos.x, cy - 8.0f), ImVec2(max.x, cy + 8.0f), IM_COL32(255, 230, 109, 45));
        }

        if (elapsed >= 1.8) {
            float pulse = (elapsed < 2.25)
                ? (0.5f + 0.5f * std::sin(static_cast<float>(elapsed) * 18.0f))
                : 1.0f;
            ImU32 color = pulse > 0.5f ? UiColor::yellow : IM_COL32(255, 230, 109, 140);
            drawTextCentered(draw, gFonts.bodyBold, 30.0f, cx, max.y - 92.0f, color, "ULTIMATE READY!");
        }
    }
    else if (eggType == "glitch") {
        static const ImVec2 shake[] = { {0, 0}, {18, -7}, {-22, 5}, {12, 9} };
        ImVec2 motion = shake[stepIndex(elapsed, 0.055, 4)];
        motion.x *= 0.6f;
        motion.y *= 0.6f;

        int noiseAlpha = 26 + 22 * stepIndex(elapsed, 0.2, 2);

        for (float ny = pos.y; ny < max.y; ny += 4.0f)
            draw->AddLine(ImVec2(pos.x, ny), ImVec2(max.x, ny),
                IM_COL32(255, 255, 255, noiseAlpha), 1.0f);

        float washWidth = size.x * 0.32f;
        draw->AddRectFilledMultiColor(
            ImVec2(pos.x, pos.y), ImVec2(pos.x + washWidth, max.y),
            IM_COL32(255, 0, 70, 70), IM_COL32(255, 0, 70, 0),
            IM_COL32(255, 0, 70, 0), IM_COL32(255, 0, 70, 70));
        draw->AddRectFilledMultiColor(
            ImVec2(max.x - washWidth, pos.y), ImVec2(max.x, max.y),
            IM_COL32(0, 160, 255, 0), IM_COL32(0, 160, 255, 70),
            IM_COL32(0, 160, 255, 70), IM_COL32(0, 160, 255, 0));

        static const float tearOffsets[] = { 0.0f, 0.09f, -0.12f, 0.06f };
        float tearX = stepped(elapsed, tearOffsets, 4, 0.06) * size.x;
        float tearTop = pos.y + size.y * 0.38f;
        float tearHeight = size.y * 0.13f;

        draw->AddRectFilled(
            ImVec2(pos.x + tearX, tearTop),
            ImVec2(max.x + tearX, tearTop + tearHeight),
            IM_COL32(15, 10, 35, 150));
        draw->AddLine(
            ImVec2(pos.x + tearX, tearTop), ImVec2(max.x + tearX, tearTop),
            IM_COL32(255, 255, 255, 217), 2.0f);
        draw->AddLine(
            ImVec2(pos.x + tearX, tearTop + tearHeight),
            ImVec2(max.x + tearX, tearTop + tearHeight),
            IM_COL32(255, 63, 210, 204), 2.0f);

        const char* slices[] = {
            "SIGNAL_0XFF", "G4M3 0V3R", "#@%& NULL", "REALITY.EXE",
            "GL1TCH", "SYS_ERR", "NO_SIGNAL", "@#%&!"
        };

        float sliceSize = clampf(size.x * 0.068f, 24.0f, 72.0f);
        float lineHeight = calcText(gFonts.mono, sliceSize, "Ag").y;
        float textTop = cy - lineHeight * 0.5f;
        float bandHeight = lineHeight / 8.0f;
        float slide = (stepIndex(elapsed, 0.06, 2) == 0 ? -0.03f : 0.04f) * size.x;

        for (int i = 0; i < 8; ++i) {
            float bandTop = textTop + bandHeight * static_cast<float>(i);
            float bandBottom = bandTop + bandHeight;

            draw->PushClipRect(
                ImVec2(pos.x, bandTop), ImVec2(max.x, bandBottom), true);

            float x = cx + motion.x + slide;

            drawTextCentered(draw, gFonts.mono, sliceSize, x - 5.0f, textTop + motion.y, kGlitchRed, slices[i]);
            drawTextCentered(draw, gFonts.mono, sliceSize, x + 5.0f, textTop + motion.y, kGlitchBlue, slices[i]);
            drawTextCentered(draw, gFonts.mono, sliceSize, x, textTop + motion.y, UiColor::green, slices[i]);

            draw->PopClipRect();
        }
    }
    else if (eggType == "lootbox") {
        bool common = lootRoll == 0;
        float shakeX = (elapsed < 1.0)
            ? std::sin(static_cast<float>(elapsed) * 80.0f) * 5.0f
            : 0.0f;
        float open = clampf(static_cast<float>((elapsed - 1.0) / 0.6), 0.0f, 1.0f);
        float chestY = pos.y + 30.0f - open * 18.0f;

        ImVec2 chestMin(cx - 46.0f + shakeX, chestY);
        ImVec2 chestMax(cx + 46.0f + shakeX, chestY + 70.0f);

        if (open > 0.4f)
            draw->AddRect(
                ImVec2(chestMin.x - 8.0f, chestMin.y - 8.0f),
                ImVec2(chestMax.x + 8.0f, chestMax.y + 8.0f),
                IM_COL32(255, 230, 109, 90), 0.0f, 4.0f);

        draw->AddRectFilled(chestMin, chestMax, UiColor::pink);
        draw->AddRect(chestMin, chestMax, UiColor::yellow, 0.0f, 5.0f);
        drawTextCentered(draw, gFonts.bodyBold, 30.0f, chestMin.x + 46.0f, chestMin.y + 16.0f, UiColor::paperDark, "?");

        if (elapsed >= 1.45) {
            std::string reward = common
                ? "Common: Stiker Kosong"
                : "Legendary: Sendok Bengkok";
            drawTextCentered(
                draw, gFonts.bodyBold, 22.0f, cx, max.y - 54.0f,
                common ? UiColor::grayText : UiColor::yellow, reward
            );
        }
    }
    else if (eggType == "paytowin") {
        for (int i = 0; i < 7; ++i) {
            float coinX = pos.x + size.x * (0.07f + static_cast<float>(i) * 0.13f);
            float coinY = pos.y - 30.0f + std::fmod(
                static_cast<float>(elapsed) * 170.0f + static_cast<float>(i) * 70.0f,
                size.y + 60.0f);
            drawTextCentered(draw, gFonts.bodyBold, 22.0f, coinX, coinY, UiColor::yellow, u8"●");
        }

        double progress = clampf(static_cast<float>(elapsed / 2.2), 0.0f, 1.0f);
        long long amount = static_cast<long long>(progress * 12500000.0);
        drawTextCentered(draw, gFonts.mono, 36.0f, cx, cy - 30.0f, UiColor::yellow, formatRupiah(amount));

        float buyer = clampf(static_cast<float>(elapsed / 2.2), 0.0f, 1.0f);
        float buyerSize = 18.0f + buyer * 26.0f;
        drawTextCentered(draw, gFonts.bodyBold, buyerSize, cx, max.y - 50.0f, UiColor::green, "PLAYER");
    }
    else if (eggType == "ace") {
        float startX = cx - 2.0f * 40.0f;

        for (int i = 0; i < 5; ++i) {
            bool hit = elapsed >= static_cast<double>(i) * 0.4;
            drawTextCentered(
                draw, gFonts.bodyBold, 24.0f,
                startX + static_cast<float>(i) * 40.0f, pos.y + 46.0f,
                hit ? UiColor::danger : IM_COL32(98, 92, 105, 255),
                u8"★"
            );
        }

        drawTextCentered(draw, gFonts.bodyBold, 54.0f, cx, cy - 24.0f, UiColor::yellow, "ACE!");
    }
    else if (eggType == "wipe") {
        float startX = cx - 1.5f * 36.0f;

        for (int i = 0; i < 4; ++i) {
            float delay = static_cast<float>(i) * 0.25f;
            float fall = clampf(static_cast<float>((elapsed - delay) / 0.5), 0.0f, 1.0f);
            int alpha = static_cast<int>(255.0f * (1.0f - fall * 0.8f));
            drawTextCentered(
                draw, gFonts.bodyBold, 26.0f,
                startX + static_cast<float>(i) * 36.0f,
                pos.y + 72.0f + fall * 80.0f,
                IM_COL32(56, 255, 179, alpha), u8"●"
            );
        }

        if (elapsed >= 1.2)
            drawTextCentered(draw, gFonts.bodyBold, 36.0f, cx, max.y - 70.0f, UiColor::danger, "TEAM WIPED");
    }
    else if (eggType == "speedrun") {
        double totalMs = std::min(elapsed * 1000.0, 2200.0);
        int centiseconds = static_cast<int>(totalMs / 10.0);
        int seconds = centiseconds / 100;
        int centis = centiseconds % 100;

        char clock[32];
        std::snprintf(clock, sizeof(clock), "00:%02d.%02d", seconds, centis);

        drawTextCentered(draw, gFonts.mono, 34.0f, cx, pos.y + 16.0f, UiColor::yellow, clock);

        float lineY = pos.y + 76.0f;
        const char* splits[] = { "START", "CHECKPOINT", "FINAL" };
        float delays[] = { 0.0f, 0.65f, 1.3f };

        for (int i = 0; i < 3; ++i) {
            if (elapsed >= delays[i]) {
                drawText(
                    draw, gFonts.mono, 16.0f,
                    ImVec2(pos.x + 16.0f, lineY + i * 24.0f),
                    i == 2 ? UiColor::danger : UiColor::green, splits[i]
                );
            }
        }

        float runX = pos.x + static_cast<float>(clampf(static_cast<float>(elapsed / 2.2), 0.0f, 1.0f)) * size.x;
        drawText(draw, gFonts.mono, 28.0f, ImVec2(runX - 12.0f, max.y - 54.0f), UiColor::pink, u8"▶");

        if (elapsed >= 2.0) {
            ImGui::PushFont(gFonts.bodyBold, 15.0f);
            const std::string record = "NEW WORLD RECORD!";
            float width = calcText(gFonts.bodyBold, 15.0f, record).x;
            drawText(draw, gFonts.bodyBold, 15.0f,
                ImVec2(max.x - 12.0f - width, max.y - 34.0f), UiColor::yellow, record);
            ImGui::PopFont();
        }
    }
    else if (eggType == "toxic") {
        if (eggToxicMuted) {
            drawTextCentered(draw, gFonts.bodyBold, 24.0f, cx, cy - 12.0f, UiColor::green, "CHAT MUTED");
        }
        else {
            for (int i = 0; i < 4; ++i) {
                float bubbleX = pos.x + size.x * (0.12f + static_cast<float>(i) * 0.22f);
                float phase = std::fmod(
                    static_cast<float>(elapsed) * 0.45f + static_cast<float>(i) * 0.25f,
                    1.0f);
                float bubbleY = max.y - phase * size.y * 0.85f;
                draw->AddCircle(ImVec2(bubbleX, bubbleY), 8.0f, IM_COL32(56, 255, 179, 120), 0, 2.0f);
            }

            float chatWidth = std::min(size.x * 0.42f, 460.0f);
            float chatHeight = 170.0f;
            ImVec2 chatMin(cx - chatWidth * 0.5f, cy - chatHeight * 0.5f);
            ImVec2 chatMax(cx + chatWidth * 0.5f, cy + chatHeight * 0.5f);
            draw->AddRectFilled(chatMin, chatMax, UiColor::paper);
            draw->AddRect(chatMin, chatMax, UiColor::danger, 0.0f, 2.0f);

            const char* messages[] = { "uninstall aja", "report!", "gg ez" };

            for (int i = 0; i < 3; ++i) {
                if (elapsed >= static_cast<double>(i) * 0.6) {
                    drawText(
                        draw, gFonts.body, 16.0f,
                        ImVec2(chatMin.x + 14.0f, chatMin.y + 14.0f + i * 34.0f),
                        UiColor::dangerSoft, messages[i]
                    );
                }
            }
        }
    }
    else if (eggType == "combo") {
        ImU32 comboColor = (comboCount >= 10) ? UiColor::danger : UiColor::ink;
        std::string label = "x" + std::to_string(comboCount);
        float comboSize = 56.0f + static_cast<float>(comboCount) * 4.0f;
        drawTextCentered(draw, gFonts.bodyBold, comboSize, cx, cy - comboSize * 0.5f, comboColor, label);

        if (comboCount >= 10)
            drawTextCentered(draw, gFonts.bodyBold, 22.0f, cx, max.y - 40.0f, UiColor::pink, u8"* * *");
    }
}

void drawOverlay() {
    if (!showEgg)
        return;

    ImGuiIO& io = ImGui::GetIO();
    ImVec2 size = io.DisplaySize;

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(size);
    ImGui::SetNextWindowFocus();

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

    ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoScrollWithMouse |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoCollapse;

    ImGui::Begin("##eggOverlay", nullptr, flags);

    ImDrawList* draw = ImGui::GetWindowDrawList();

    draw->AddRectFilled(ImVec2(0, 0), size, UiColor::overlayBg);

    for (float sy = 0.0f; sy < size.y; sy += 8.0f)
        draw->AddLine(ImVec2(0, sy), ImVec2(size.x, sy), IM_COL32(56, 255, 179, 10), 1.0f);

    ImU32 accent = accentColor();
    draw->AddRect(ImVec2(8, 8), ImVec2(size.x - 8, size.y - 8), accent, 0.0f, 2.0f);

    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        showEgg = false;

    ImGui::PushFont(gFonts.bodyBold, 13.0f);
    float exitWidth = calcText(gFonts.bodyBold, 13.0f, "EXIT").x + 32.0f;
    ImGui::PopFont();

    ImVec2 exitMin(size.x - 20.0f - exitWidth, 18.0f);
    ImVec2 exitMax(exitMin.x + exitWidth, exitMin.y + 38.0f);

    ImGui::SetCursorScreenPos(exitMin);
    bool exitClicked = ImGui::InvisibleButton("##exit", ImVec2(exitWidth, 38.0f));
    bool exitHovered = ImGui::IsItemHovered();

    draw->AddRectFilled(exitMin, exitMax, exitHovered ? UiColor::white : UiColor::black);
    draw->AddRect(exitMin, exitMax, UiColor::white, 0.0f, 1.0f);

    ImGui::PushFont(gFonts.bodyBold, 13.0f);
    drawTextCentered(
        draw, gFonts.bodyBold, 13.0f,
        exitMin.x + exitWidth * 0.5f,
        exitMin.y + (38.0f - calcText(gFonts.bodyBold, 13.0f, "EXIT").y) * 0.5f,
        exitHovered ? UiColor::black : UiColor::white, "EXIT"
    );
    ImGui::PopFont();

    if (exitClicked)
        showEgg = false;

    double elapsed = ImGui::GetTime() - eggOpenedAt;

    // Combo: Enter menaikkan hitungan; diam > 2 detik mereset.
    if (eggType == "combo") {
        if (elapsed > 0.15 && ImGui::IsKeyPressed(ImGuiKey_Enter, false)) {
            comboCount = std::min(comboCount + 1, 10);
            comboLastAt = ImGui::GetTime();

            if (comboCount >= 10) {
                eggTitle = "UNSTOPPABLE!";
                eggMessage = "Combo sempurna! Kamu tak terhentikan.";
            }
        }

        if (comboCount > 1 && ImGui::GetTime() - comboLastAt > 2.0) {
            comboCount = 1;
            eggTitle = "COMBO x1";
            eggMessage = "Combo pecah! Tekan Enter lagi untuk mulai ulang.";
        }
    }

    float contentWidth = std::min(680.0f, size.x - 44.0f);
    float centerX = size.x * 0.5f;

    ImGui::PushFont(gFonts.bodyBold, 12.0f);
    ImVec2 kickerSize = calcText(gFonts.bodyBold, 12.0f, eggKicker);
    ImGui::PopFont();

    float titleFontSize = 56.0f;
    ImGui::PushFont(gFonts.serif, titleFontSize);
    ImVec2 titleSize = calcText(gFonts.serif, titleFontSize, eggTitle);

    if (titleSize.x > contentWidth) {
        titleFontSize = 56.0f * contentWidth / titleSize.x;
        titleSize = calcText(gFonts.serif, titleFontSize, eggTitle);
    }
    ImGui::PopFont();

    ImGui::PushFont(gFonts.mono, 30.0f);
    ImVec2 artSize = calcText(gFonts.mono, 30.0f, eggArt);
    ImGui::PopFont();

    ImGui::PushFont(gFonts.body, 16.0f);
    std::vector<std::string> messageLines = wrapWords(gFonts.body, 16.0f, eggMessage, contentWidth);
    float messageLineHeight = calcText(gFonts.body, 16.0f, "Ag").y;
    ImGui::PopFont();

    float messageHeight = messageLines.size() * messageLineHeight;

    float kickerY;
    float titleY;
    float artY = 0.0f;
    float messageY;

    if (eggHasScene) {
        drawStage(ImVec2(0, 0), size, elapsed, true);
        draw->AddRect(ImVec2(8, 8), ImVec2(size.x - 8, size.y - 8), accent, 0.0f, 2.0f);

        kickerY = size.y * 0.03f;
        titleY = size.y * 0.08f;
        messageY = size.y * 0.23f;
    }
    else {
        float totalHeight = kickerSize.y + 16.0f + titleSize.y + 22.0f
            + artSize.y + 20.0f + messageHeight;

        kickerY = std::max(24.0f, (size.y - totalHeight) * 0.5f);
        titleY = kickerY + kickerSize.y + 16.0f;
        artY = titleY + titleSize.y + 22.0f;
        messageY = artY + artSize.y + 20.0f;
    }

    ImGui::PushFont(gFonts.bodyBold, 12.0f);

    if (eggType == "glitch") {
        drawTextSpacedCentered(draw, gFonts.bodyBold, 12.0f, centerX - 3.0f, kickerY,
            kGlitchRed, eggKicker, 2.4f);
        drawTextSpacedCentered(draw, gFonts.bodyBold, 12.0f, centerX + 3.0f, kickerY,
            kGlitchBlue, eggKicker, 2.4f);
    }

    drawTextSpacedCentered(
        draw, gFonts.bodyBold, 12.0f, centerX, kickerY,
        kickerColor(), eggKicker, 2.4f
    );
    ImGui::PopFont();

    ImGui::PushFont(gFonts.serif, titleFontSize);

    if (eggType == "glitch") {
        static const float jitter[] = { 0.0f, 9.0f, -12.0f, 4.0f };
        float shift = stepped(elapsed, jitter, 4, 0.06) * 0.6f;

        drawTextCentered(draw, gFonts.serif, titleFontSize, centerX + shift - 6.0f, titleY, kGlitchRed, eggTitle);
        drawTextCentered(draw, gFonts.serif, titleFontSize, centerX + shift + 6.0f, titleY, kGlitchBlue, eggTitle);
        drawTextCentered(draw, gFonts.serif, titleFontSize, centerX + shift, titleY, UiColor::white, eggTitle);
    }
    else {
        drawTextCentered(draw, gFonts.serif, titleFontSize, centerX + 4.0f, titleY + 4.0f,
            IM_COL32(91, 61, 168, 150), eggTitle);
        drawTextCentered(draw, gFonts.serif, titleFontSize, centerX, titleY,
            titleColor(), eggTitle);
    }

    ImGui::PopFont();

    if (!eggHasScene) {
        ImGui::PushFont(gFonts.mono, 30.0f);
        drawMultilineCentered(draw, gFonts.mono, 30.0f, centerX, artY, UiColor::yellow, eggArt);
        ImGui::PopFont();
    }

    ImGui::PushFont(gFonts.body, 16.0f);

    float lineY = messageY;

    for (const std::string& line : messageLines) {
        if (eggType == "glitch") {
            drawTextCentered(draw, gFonts.body, 16.0f, centerX - 3.0f, lineY, kGlitchRed, line);
            drawTextCentered(draw, gFonts.body, 16.0f, centerX + 3.0f, lineY, kGlitchBlue, line);
        }

        drawTextCentered(draw, gFonts.body, 16.0f, centerX, lineY, UiColor::soft, line);
        lineY += messageLineHeight;
    }
    ImGui::PopFont();

    float y;

    if (eggHasScene)
        y = std::max(messageY + messageHeight + 18.0f, size.y * 0.96f - 40.0f);
    else
        y = messageY + messageHeight + 18.0f;


    if (eggType == "combo") {
        ImGui::PushFont(gFonts.body, 13.0f);
        drawTextCentered(
            draw, gFonts.body, 13.0f, centerX, y,
            UiColor::soft,
            "Tekan Enter untuk menaikkan combo. Jangan diam selama 2 detik!"
        );
        ImGui::PopFont();
    }
    else if (eggType == "toxic") {
        std::string label = eggToxicMuted ? "Chat dibisukan" : "Mute All";

        ImGui::PushFont(gFonts.bodyBold, 13.0f);
        float buttonWidth = calcText(gFonts.bodyBold, 13.0f, label).x + 36.0f;
        ImGui::PopFont();

        ImVec2 buttonMin(centerX - buttonWidth * 0.5f, y);
        ImVec2 buttonMax(buttonMin.x + buttonWidth, y + 40.0f);

        ImGui::SetCursorScreenPos(buttonMin);
        bool clicked = ImGui::InvisibleButton("##mute", ImVec2(buttonWidth, 40.0f));
        bool hovered = ImGui::IsItemHovered() && !eggToxicMuted;

        draw->AddRectFilled(buttonMin, buttonMax, eggToxicMuted ? UiColor::lineStrong : UiColor::green);
        draw->AddRect(buttonMin, buttonMax, UiColor::green, 0.0f, 2.0f);

        ImGui::PushFont(gFonts.bodyBold, 13.0f);
        drawTextCentered(
            draw, gFonts.bodyBold, 13.0f,
            centerX, y + (40.0f - calcText(gFonts.bodyBold, 13.0f, label).y) * 0.5f,
            eggToxicMuted ? UiColor::muted : UiColor::paperDark, label
        );
        ImGui::PopFont();

        if (clicked && !eggToxicMuted) {
            eggToxicMuted = true;
            eggMessage = "Chat dibisukan. Fokus ke permainan!";
        }

        (void)hovered;
    }

    ImGui::End();
    ImGui::PopStyleVar(3);
}
}

void renderWebUi(RedBlackTree& tree) {
    ImGuiIO& io = ImGui::GetIO();

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

    ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoScrollWithMouse |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBringToFrontOnFocus;

    ImGui::Begin("##root", nullptr, flags);

    drawBackground(io.DisplaySize);

    // Simpan status di awal frame: showEgg bisa berubah di tengah drawSearchPage
    // (saat pencarian memicu easter egg), sehingga Begin/EndDisabled harus
    // memakai nilai yang sama.
    const bool blockInput = showEgg;

    if (blockInput)
        ImGui::BeginDisabled();

    drawSearchPage(tree);

    if (blockInput)
        ImGui::EndDisabled();

    ImGui::End();

    ImGui::PopStyleVar(3);

    drawOverlay();
}
