#include "WebUi.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

#include "AppState.hpp"
#include "Dictionary.hpp"
#include "DrawUtils.hpp"
#include "EggRegistry.hpp"
#include "Engine.hpp"
#include "TextUtils.hpp"
#include "UiTheme.hpp"

namespace {

constexpr float kSearchHeight = 66.0f;
constexpr float kPageWidth = 760.0f;
constexpr float kCardPadding = 24.0f;
constexpr float kCardGap = 24.0f;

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


char gSearchBuffer[256] = "";
std::string gPendingQuery;

std::vector<std::string> gSuggestions;
bool gSuggestionsVisible = false;
int gSuggestionIndex = -1;
ImVec2 gSuggestAnchor(0.0f, 0.0f);
float gSuggestWidth = 0.0f;
ImVec2 gSearchRectMin(0.0f, 0.0f);
ImVec2 gSearchRectMax(0.0f, 0.0f);

float gScrollY = 0.0f;
float gMaxScroll = 0.0f;
float gContentBottom = 0.0f;
bool gPointerOverGlossary = false;

bool gEngineSwitchPending = false;
EngineType gPendingEngine = EngineType::RedBlackTree;

int editDistance(const std::string& a, const std::string& b) {
    std::vector<int> previous(b.size() + 1);
    std::vector<int> current(b.size() + 1);

    for (size_t j = 0; j <= b.size(); ++j)
        previous[j] = static_cast<int>(j);

    for (size_t i = 1; i <= a.size(); ++i) {
        current[0] = static_cast<int>(i);

        for (size_t j = 1; j <= b.size(); ++j) {
            int cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
            current[j] = std::min({
                previous[j] + 1,
                current[j - 1] + 1,
                previous[j - 1] + cost
            });
        }

        previous.swap(current);
    }

    return previous[b.size()];
}

bool startsWith(const std::string& text, const std::string& prefix) {
    return text.size() >= prefix.size() &&
        text.compare(0, prefix.size(), prefix) == 0;
}

int fuzzyThreshold(size_t length) {
    return length <= 4 ? 2 : 1;
}

std::vector<std::string> buildSuggestions(
    const EggRegistry& eggs,
    const std::vector<std::string>& keys,
    const std::string& raw
) {
    std::vector<std::string> suggestions;
    std::string query = lowercase(trim(raw));

    if (query.empty() || eggs.contains(query))
        return suggestions;

    auto addUnique = [&suggestions](const std::string& key) {
        if (suggestions.size() >= 6)
            return;

        for (const std::string& existing : suggestions) {
            if (existing == key)
                return;
        }

        suggestions.push_back(key);
    };

    std::vector<std::string> prefixMatches;

    for (const std::string& key : keys) {
        if (startsWith(key, query))
            prefixMatches.push_back(key);
    }

    std::sort(prefixMatches.begin(), prefixMatches.end(),
        [](const std::string& a, const std::string& b) {
            if (a.size() != b.size())
                return a.size() < b.size();
            return a < b;
        });

    for (const std::string& key : prefixMatches)
        addUnique(key);

    if (query.size() >= 2) {
        for (const std::string& key : keys) {
            if (!startsWith(key, query) && key.find(query) != std::string::npos)
                addUnique(key);
        }

        std::vector<std::pair<int, std::string>> fuzzyMatches;

        int limit = fuzzyThreshold(query.size());

        for (const std::string& key : keys) {
            int distance = editDistance(query, key);

            if (distance <= limit)
                fuzzyMatches.push_back({distance, key});
        }

        std::sort(fuzzyMatches.begin(), fuzzyMatches.end(),
            [](const auto& a, const auto& b) {
                if (a.first != b.first)
                    return a.first < b.first;
                return a.second < b.second;
            });

        for (const auto& match : fuzzyMatches)
            addUnique(match.second);
    }

    return suggestions;
}

void rememberQuery(const std::string& key) {
    auto existing = std::find(searchHistory.begin(), searchHistory.end(), key);

    if (existing != searchHistory.end())
        searchHistory.erase(existing);

    searchHistory.insert(searchHistory.begin(), key);

    if (searchHistory.size() > 8)
        searchHistory.pop_back();
}

void performSearch(DictionaryEngine& engine, const std::string& raw) {
    std::string cleaned = trim(raw);
    std::string key = lowercase(cleaned);

    if (key.empty())
        return;

    hasSearched = true;
    lastQuery = key;
    lastResolvedKey = key;
    std::snprintf(gSearchBuffer, sizeof(gSearchBuffer), "%s", cleaned.c_str());

    rememberQuery(key);

    if (EasterEgg* egg = engine.eggs().find(key)) {
        if (!engine.contains(key)) {
            engine.insert(key, "Kata rahasia Easter Egg", true);
            engine.finalize();
        }

        // Pointer egg ikut tersimpan di node RBT/Hash Map dan dikembalikan
        // lewat SearchResult; UI memanggilnya lewat virtual dispatch.
        const SearchResult& secretResult = engine.search(key);
        EasterEgg* active = secretResult.gimmick ? secretResult.gimmick : egg;

        resultTitle = "Secret unlocked!";
        resultIngredients = "Easter egg rahasia: " + key;
        resultSteps = "Kamu menemukan event tersembunyi di dalam kamus.";

        engine.eggs().trigger(active, ImGui::GetTime());
        showEgg = true;
        return;
    }

    const SearchResult& result = engine.search(key);

    if (result.found) {
        resultTitle = key;
        resultIngredients = "Arti: " + result.translation;
        resultSteps = "Istilah ini umum digunakan dalam permainan dan esports.";
        return;
    }

    std::string closest;
    int bestDistance = 100;

    if (key.size() >= 3) {
        int limit = fuzzyThreshold(key.size());

        for (const std::string& candidate : engine.keys()) {
            int distance = editDistance(key, candidate);

            if (distance <= limit && distance < bestDistance) {
                bestDistance = distance;
                closest = candidate;
            }
        }
    }

    if (!closest.empty()) {
        const SearchResult& fuzzy = engine.search(closest);
        lastResolvedKey = closest;
        resultTitle = closest;
        resultIngredients = "Arti: " + fuzzy.translation;
        resultSteps = "Tidak ada \"" + key + "\". Menampilkan hasil terdekat: \"" + closest + "\".";
        return;
    }

    resultTitle = "Istilah tidak ditemukan";
    resultIngredients = "Coba istilah lain";
    resultSteps = "Tidak ada istilah gaming dengan kata \"" + cleaned + "\".";
}

float drawBrandRow(ImVec2 pos, float width) {
    ImDrawList* draw = ImGui::GetWindowDrawList();

    float markSize = 38.0f;

    draw->AddRectFilled(
        ImVec2(pos.x + 4.0f, pos.y + 4.0f),
        ImVec2(pos.x + markSize + 4.0f, pos.y + markSize + 4.0f),
        UiColor::green, 4.0f);
    draw->AddRectFilled(
        pos, ImVec2(pos.x + markSize, pos.y + markSize),
        UiColor::pink, 4.0f);

    ImGui::PushFont(gFonts.serif, 16.0f);
    drawTextCentered(draw, gFonts.serif, 16.0f,
        pos.x + markSize * 0.5f,
        pos.y + (markSize - calcText(gFonts.serif, 16.0f, "GA").y) * 0.5f,
        UiColor::white, "GA");
    ImGui::PopFont();

    drawText(draw, gFonts.serif, 20.0f,
        ImVec2(pos.x + markSize + 12.0f, pos.y + 1.0f), UiColor::ink, "Gamers Assemble");

    drawText(draw, gFonts.body, 11.0f,
        ImVec2(pos.x + markSize + 12.0f, pos.y + 25.0f),
        UiColor::muted, "Kamus Istilah Gaming & Esports");

    float buttonSize = 34.0f;

    ImGui::PushFont(gFonts.bodyBold, 12.0f);
    std::string panelLabel = showPanels ? "Sembunyikan Panel" : "Tampilkan Panel";
    float panelWidth = calcText(gFonts.bodyBold, 12.0f, panelLabel).x + 28.0f;
    ImGui::PopFont();

    ImVec2 panelMin(pos.x + width - buttonSize - 10.0f - panelWidth, pos.y + 2.0f);
    ImVec2 panelMax(panelMin.x + panelWidth, panelMin.y + 34.0f);

    ImGui::SetCursorScreenPos(panelMin);
    bool panelClicked = ImGui::InvisibleButton("##togglePanels", ImVec2(panelWidth, 34.0f));
    bool panelHovered = ImGui::IsItemHovered();

    if (panelHovered)
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    draw->AddRectFilled(panelMin, panelMax,
        showPanels ? UiColor::green : (panelHovered ? IM_COL32(45, 40, 90, 255) : UiColor::paperDark),
        4.0f);
    draw->AddRect(panelMin, panelMax,
        showPanels ? UiColor::green : UiColor::lineStrong, 4.0f, 1.0f);

    ImGui::PushFont(gFonts.bodyBold, 12.0f);
    drawTextCentered(draw, gFonts.bodyBold, 12.0f,
        panelMin.x + panelWidth * 0.5f,
        panelMin.y + (34.0f - calcText(gFonts.bodyBold, 12.0f, panelLabel).y) * 0.5f,
        showPanels ? UiColor::paperDark : UiColor::soft, panelLabel);
    ImGui::PopFont();

    if (panelClicked)
        showPanels = !showPanels;

    ImVec2 buttonMin(pos.x + width - buttonSize, pos.y + 2.0f);
    ImVec2 buttonCenter(buttonMin.x + buttonSize * 0.5f, buttonMin.y + buttonSize * 0.5f);

    ImGui::SetCursorScreenPos(buttonMin);
    bool clicked = ImGui::InvisibleButton("##about", ImVec2(buttonSize, buttonSize));
    bool hovered = ImGui::IsItemHovered();

    if (hovered)
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    draw->AddCircleFilled(buttonCenter, buttonSize * 0.5f,
        hovered ? UiColor::green : UiColor::paper);
    draw->AddCircle(buttonCenter, buttonSize * 0.5f,
        hovered ? UiColor::green : UiColor::lineStrong, 0, 1.0f);

    ImGui::PushFont(gFonts.bodyBold, 16.0f);
    drawTextCentered(draw, gFonts.bodyBold, 16.0f, buttonCenter.x,
        buttonCenter.y - calcText(gFonts.bodyBold, 16.0f, "?").y * 0.5f,
        hovered ? UiColor::paperDark : UiColor::ink, "?");
    ImGui::PopFont();

    if (clicked)
        showAbout = true;

    return 44.0f;
}

bool drawSearchBox(
    DictionaryEngine& engine,
    ImVec2 pos,
    float width,
    float& outHeight
) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 max(pos.x + width, pos.y + kSearchHeight);

    outHeight = kSearchHeight;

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
        gSearchBuffer,
        sizeof(gSearchBuffer),
        ImGuiInputTextFlags_EnterReturnsTrue
    );

    bool inputActive = ImGui::IsItemActive();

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

    gSearchRectMin = pos;
    gSearchRectMax = max;

    gSuggestions = buildSuggestions(engine.eggs(), engine.keys(), gSearchBuffer);

    if (gSearchBuffer[0] == '\0') {
        gSuggestionsVisible = false;
        gSuggestionIndex = -1;
    }
    else if (inputActive) {
        gSuggestionsVisible = !gSuggestions.empty();
    }

    if (gSuggestions.empty())
        gSuggestionsVisible = false;

    gSuggestAnchor = ImVec2(pos.x, pos.y + kSearchHeight + 6.0f);
    gSuggestWidth = width;

    if (gSuggestionsVisible) {
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow, false))
            gSuggestionIndex = std::min(gSuggestionIndex + 1, static_cast<int>(gSuggestions.size()) - 1);

        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow, false))
            gSuggestionIndex = std::max(gSuggestionIndex - 1, -1);
    }
    else {
        gSuggestionIndex = -1;
    }

    if (submitted || clicked) {
        std::string query = gSearchBuffer;

        if (submitted && gSuggestionsVisible && !gSuggestions.empty()) {
            size_t index = gSuggestionIndex >= 0 &&
                gSuggestionIndex < static_cast<int>(gSuggestions.size())
                ? static_cast<size_t>(gSuggestionIndex)
                : 0;
            query = gSuggestions[index];
        }

        performSearch(engine, query);
        gSuggestionsVisible = false;
        gSuggestionIndex = -1;
    }

    return submitted || clicked;
}

float drawResultCard(ImVec2 pos, float width) {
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

    return cardHeight;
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

void drawSuggestions() {
    if (!gSuggestionsVisible || gSuggestions.empty())
        return;

    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImGuiIO& io = ImGui::GetIO();

    ImVec2 mouse = io.MousePos;
    bool insideSearch = mouse.x >= gSearchRectMin.x && mouse.x <= gSearchRectMax.x &&
        mouse.y >= gSearchRectMin.y && mouse.y <= gSearchRectMax.y;

    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        gSuggestionsVisible = false;
        return;
    }

    if (ImGui::IsMouseClicked(0) && !insideSearch) {
        // Biarkan klik pada baris saran diproses; klik di luar akan menutup dropdown.
        float heightGuess = 12.0f + 30.0f * static_cast<float>(gSuggestions.size());
        bool insideDrop = mouse.x >= gSuggestAnchor.x &&
            mouse.x <= gSuggestAnchor.x + gSuggestWidth &&
            mouse.y >= gSuggestAnchor.y &&
            mouse.y <= gSuggestAnchor.y + heightGuess;

        if (!insideDrop) {
            gSuggestionsVisible = false;
            return;
        }
    }

    float rowHeight = 30.0f;
    float pad = 6.0f;
    float height = pad * 2.0f + rowHeight * static_cast<float>(gSuggestions.size());

    ImVec2 pos = gSuggestAnchor;
    pos.y = clampf(pos.y, 8.0f, io.DisplaySize.y - height - 8.0f);
    ImVec2 max(pos.x + gSuggestWidth, pos.y + height);

    drawShadowPanel(
        draw, pos, max, 10.0f, ImVec2(4.0f, 4.0f),
        UiColor::shadow, UiColor::paper, UiColor::lineStrong, 1.0f
    );

    float y = pos.y + pad;

    for (size_t i = 0; i < gSuggestions.size(); ++i) {
        ImVec2 rowMin(pos.x + pad, y);
        ImVec2 rowMax(max.x - pad, y + rowHeight);

        ImGui::SetCursorScreenPos(rowMin);
        ImGui::PushID(static_cast<int>(i));
        bool clicked = ImGui::InvisibleButton(
            "##suggestion",
            ImVec2(rowMax.x - rowMin.x, rowHeight)
        );
        bool hovered = ImGui::IsItemHovered();
        bool selected = static_cast<int>(i) == gSuggestionIndex;

        if (hovered)
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

        if (hovered || selected)
            draw->AddRectFilled(rowMin, rowMax, IM_COL32(56, 255, 179, selected ? 55 : 30), 3.0f);

        ImGui::PushFont(gFonts.bodyBold, 14.0f);
        drawText(
            draw, gFonts.bodyBold, 14.0f,
            ImVec2(rowMin.x + 8.0f, rowMin.y + 6.0f),
            selected ? UiColor::green : UiColor::soft,
            gSuggestions[i]
        );
        ImGui::PopFont();

        ImGui::PopID();

        if (clicked) {
            gPendingQuery = gSuggestions[i];
            gSuggestionsVisible = false;
            gSuggestionIndex = -1;
        }

        y += rowHeight;
    }
}

float drawCardBase(ImVec2 pos, float width, float height) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 max(pos.x + width, pos.y + height);

    drawShadowPanel(
        draw, pos, max, 12.0f, ImVec2(6.0f, 6.0f),
        UiColor::shadow, UiColor::paper, UiColor::line, 1.0f
    );

    return pos.y + 20.0f;
}

void drawMetricRow(
    ImDrawList* draw,
    float x,
    float y,
    float width,
    const std::string& label,
    const std::string& value,
    ImU32 valueColor
) {
    drawText(draw, gFonts.body, 12.0f, ImVec2(x, y), UiColor::muted, label);

    float valueWidth = calcText(gFonts.bodyBold, 13.0f, value).x;
    drawText(draw, gFonts.bodyBold, 13.0f,
        ImVec2(x + width - valueWidth, y - 1.0f), valueColor, value);
}

bool drawEngineButton(
    ImVec2 pos,
    float width,
    const char* label,
    bool active
) {
    ImVec2 max(pos.x + width, pos.y + 32.0f);

    ImGui::SetCursorScreenPos(pos);
    bool clicked = ImGui::InvisibleButton(label, ImVec2(width, 32.0f));
    bool hovered = ImGui::IsItemHovered();

    if (hovered)
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImU32 background = active
        ? UiColor::green
        : (hovered ? IM_COL32(45, 40, 90, 255) : UiColor::paperDark);

    draw->AddRectFilled(pos, max, background, 4.0f);
    draw->AddRect(pos, max, active ? UiColor::green : UiColor::lineStrong, 4.0f, 1.0f);

    ImGui::PushFont(gFonts.bodyBold, 12.0f);
    drawTextCentered(
        draw, gFonts.bodyBold, 12.0f,
        pos.x + width * 0.5f,
        pos.y + (32.0f - calcText(gFonts.bodyBold, 12.0f, label).y) * 0.5f,
        active ? UiColor::paperDark : UiColor::soft,
        label
    );
    ImGui::PopFont();

    return clicked;
}

void drawTreeCanvas(DictionaryEngine& engine, ImVec2 pos, float width, float height) {
    ImDrawList* draw = ImGui::GetWindowDrawList();

    std::vector<RedBlackTree::NodeView> nodes;
    engine.snapshot(nodes);

    if (nodes.empty()) {
        drawText(draw, gFonts.body, 12.0f, ImVec2(pos.x, pos.y), UiColor::muted, "Pohon kosong.");
        return;
    }

    int maxDepth = 0;

    for (const RedBlackTree::NodeView& node : nodes)
        maxDepth = std::max(maxDepth, node.depth);

    std::vector<float> slots(nodes.size(), 0.0f);
    int counter = 0;

    std::function<void(int)> assign = [&](int index) {
        if (index < 0)
            return;

        assign(nodes[static_cast<size_t>(index)].left);
        slots[static_cast<size_t>(index)] = static_cast<float>(counter++);
        assign(nodes[static_cast<size_t>(index)].right);
    };

    assign(0);

    float marginX = 14.0f;
    float marginTop = 10.0f;
    float legendHeight = 18.0f;
    float usableHeight = height - legendHeight - marginTop;
    float span = counter > 1
        ? (width - marginX * 2.0f) / static_cast<float>(counter - 1)
        : 0.0f;

    auto nodePos = [&](int index) {
        float nodeX = pos.x + marginX + slots[static_cast<size_t>(index)] * span;
        float nodeY = pos.y + marginTop + (maxDepth > 0
            ? static_cast<float>(nodes[static_cast<size_t>(index)].depth) * usableHeight
                / static_cast<float>(maxDepth)
            : 0.0f);
        return ImVec2(nodeX, nodeY);
    };

    const SearchResult& result = engine.lastResult();

    auto onPath = [&](const std::string& key) {
        for (const TraceStep& step : result.trace) {
            if (step.key == key)
                return true;
        }
        return false;
    };

    std::string foundKey;

    if (result.found && !result.trace.empty())
        foundKey = result.trace.back().key;

    for (size_t i = 0; i < nodes.size(); ++i) {
        if (nodes[i].left >= 0) {
            bool highlighted = onPath(nodes[i].key) &&
                onPath(nodes[static_cast<size_t>(nodes[i].left)].key);
            draw->AddLine(nodePos(static_cast<int>(i)),
                nodePos(nodes[i].left),
                highlighted ? UiColor::green : IM_COL32(120, 112, 170, 170),
                highlighted ? 2.0f : 1.0f);
        }

        if (nodes[i].right >= 0) {
            bool highlighted = onPath(nodes[i].key) &&
                onPath(nodes[static_cast<size_t>(nodes[i].right)].key);
            draw->AddLine(nodePos(static_cast<int>(i)),
                nodePos(nodes[i].right),
                highlighted ? UiColor::green : IM_COL32(120, 112, 170, 170),
                highlighted ? 2.0f : 1.0f);
        }
    }

    float radius = 6.5f;

    for (size_t i = 0; i < nodes.size(); ++i) {
        ImVec2 center = nodePos(static_cast<int>(i));
        ImU32 fill = nodes[i].black ? IM_COL32(12, 10, 24, 255) : UiColor::pink;
        ImU32 border = nodes[i].black ? IM_COL32(200, 196, 230, 220) : UiColor::pink;

        draw->AddCircleFilled(center, radius, fill);
        draw->AddCircle(center, radius, border, 0, 1.2f);

        if (onPath(nodes[i].key))
            draw->AddCircle(center, radius + 2.5f, UiColor::yellow, 0, 1.2f);

        if (!foundKey.empty() && nodes[i].key == foundKey)
            draw->AddCircle(center, radius + 4.5f, UiColor::green, 0, 1.5f);

        std::string label = nodes[i].key;

        if (label.size() > 10)
            label = label.substr(0, 9) + ".";

        float labelWidth = calcText(gFonts.body, 7.5f, label).x;
        float labelY = (i % 2 == 0)
            ? center.y + radius + 2.0f
            : center.y - radius - 10.0f;

        if (labelY < pos.y + 2.0f)
            labelY = center.y + radius + 2.0f;

        if (labelY > pos.y + height - 18.0f)
            labelY = center.y - radius - 10.0f;

        float labelX = clampf(center.x - labelWidth * 0.5f,
            pos.x, pos.x + width - labelWidth);

        bool secretNode = engine.eggs().contains(nodes[i].key);

        if (secretNode)
            draw->AddCircle(center, radius + 1.0f, UiColor::yellow, 0, 1.5f);

        drawText(draw, gFonts.body, 7.5f,
            ImVec2(labelX, labelY),
            secretNode ? UiColor::yellow
                : (nodes[i].black ? UiColor::muted : UiColor::pink),
            label);

        ImGui::SetCursorScreenPos(ImVec2(center.x - radius - 3.0f, center.y - radius - 3.0f));
        ImGui::PushID(static_cast<int>(i));
        bool hovered = ImGui::InvisibleButton("##treeNode",
            ImVec2(radius * 2.0f + 6.0f, radius * 2.0f + 6.0f));
        ImGui::PopID();

        if (hovered) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            ImGui::SetTooltip("%s (%s)\ndepth %d%s",
                nodes[i].key.c_str(),
                nodes[i].black ? "BLACK" : "RED",
                nodes[i].depth,
                secretNode ? "\nEASTER EGG" : "");
        }
    }

    float legendY = pos.y + height - legendHeight + 5.0f;

    draw->AddCircleFilled(ImVec2(pos.x + 4.0f, legendY), 4.0f, UiColor::pink);
    drawText(draw, gFonts.body, 10.0f, ImVec2(pos.x + 12.0f, legendY - 6.0f), UiColor::muted, "RED");

    draw->AddCircleFilled(ImVec2(pos.x + 48.0f, legendY), 4.0f, IM_COL32(12, 10, 24, 255));
    draw->AddCircle(ImVec2(pos.x + 48.0f, legendY), 4.0f, UiColor::soft, 0, 1.0f);
    drawText(draw, gFonts.body, 10.0f, ImVec2(pos.x + 56.0f, legendY - 6.0f), UiColor::muted, "BLACK");

    draw->AddCircle(ImVec2(pos.x + 104.0f, legendY), 5.0f, UiColor::yellow, 0, 1.0f);
    drawText(draw, gFonts.body, 10.0f, ImVec2(pos.x + 113.0f, legendY - 6.0f), UiColor::muted, "RUTE");
}

float drawInspectorCard(DictionaryEngine& engine, ImVec2 pos, float width) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const SearchResult& result = engine.lastResult();

    bool isRbt = engine.engine() == EngineType::RedBlackTree;
    bool isHash = !isRbt;

    float pad = 20.0f;
    float contentWidth = width - pad * 2.0f;

    int metricRows = (isHash ? 5 : 3) + (engine.secretCount() > 0 ? 1 : 0);
    int routeRows = 1;

    int totalKeys = static_cast<int>(engine.keys().size());
    float treeHeight = std::min(280.0f,
        200.0f + static_cast<float>(std::max(0, totalKeys - 20)) * 5.0f);

    if (hasSearched)
        routeRows = isRbt
            ? static_cast<int>(result.trace.size()) + 1
            : 2;

    float height = pad
        + 12.0f + 6.0f
        + 18.0f + 2.0f + 12.0f
        + 10.0f + 32.0f + 14.0f
        + metricRows * 22.0f
        + 12.0f + 12.0f + 6.0f
        + routeRows * 20.0f
        + 10.0f
        + (isRbt ? 12.0f + 6.0f + treeHeight + 8.0f : 0.0f)
        + pad;

    float y = drawCardBase(pos, width, height);

    drawTextSpaced(draw, gFonts.bodyBold, 10.0f,
        ImVec2(pos.x + pad, y), UiColor::muted, "DATA STRUCTURE INSPECTOR", 1.3f);
    y += 12.0f + 6.0f;

    ImGui::PushFont(gFonts.bodyBold, 14.0f);
    drawText(draw, gFonts.bodyBold, 14.0f,
        ImVec2(pos.x + pad, y), UiColor::ink, engine.engineName(), contentWidth);
    ImGui::PopFont();
    y += 18.0f + 2.0f;

    drawText(draw, gFonts.body, 11.0f,
        ImVec2(pos.x + pad, y), UiColor::green,
        std::string("Kompleksitas ") + engine.engineComplexity());
    y += 12.0f + 10.0f;

    float buttonWidth = (contentWidth - 8.0f) * 0.5f;

    if (drawEngineButton(ImVec2(pos.x + pad, y), buttonWidth, "Red-Black Tree", isRbt) && isHash) {
        gPendingEngine = EngineType::RedBlackTree;
        gEngineSwitchPending = true;
    }

    if (drawEngineButton(ImVec2(pos.x + pad + buttonWidth + 8.0f, y), buttonWidth, "Hash Map", isHash) && isRbt) {
        gPendingEngine = EngineType::CustomHashMap;
        gEngineSwitchPending = true;
    }

    y += 32.0f + 14.0f;

    drawMetricRow(draw, pos.x + pad, y, contentWidth,
        "Ukuran Kamus", std::to_string(engine.size()) + " istilah", UiColor::ink);
    y += 22.0f;

    if (isRbt) {
        drawMetricRow(draw, pos.x + pad, y, contentWidth,
            "Kedalaman Node",
            hasSearched && result.depth >= 0 ? std::to_string(result.depth) : "-",
            UiColor::ink);
    }
    else {
        drawMetricRow(draw, pos.x + pad, y, contentWidth,
            "Bucket",
            hasSearched
                ? "#" + std::to_string(result.bucketIndex) + " / " + std::to_string(result.bucketCount)
                : "-",
            UiColor::ink);
    }
    y += 22.0f;

    char elapsedText[48];

    if (hasSearched)
        std::snprintf(elapsedText, sizeof(elapsedText), "%.4f ms", result.elapsedMs);
    else
        std::snprintf(elapsedText, sizeof(elapsedText), "-");

    drawMetricRow(draw, pos.x + pad, y, contentWidth,
        "Waktu Eksekusi", elapsedText, UiColor::green);
    y += 22.0f;

    if (engine.secretCount() > 0) {
        drawMetricRow(draw, pos.x + pad, y, contentWidth,
            "Rahasia Ditemukan", std::to_string(engine.secretCount()), UiColor::yellow);
        y += 22.0f;
    }

    if (isHash) {
        drawMetricRow(draw, pos.x + pad, y, contentWidth,
            "Panjang Chain",
            hasSearched ? std::to_string(result.chainLength) : "-",
            UiColor::ink);
        y += 22.0f;

        char loadFactorText[32];

        if (hasSearched)
            std::snprintf(loadFactorText, sizeof(loadFactorText), "%.2f", result.loadFactor);
        else
            std::snprintf(loadFactorText, sizeof(loadFactorText), "-");

        drawMetricRow(draw, pos.x + pad, y, contentWidth,
            "Load Factor", loadFactorText, UiColor::ink);
        y += 22.0f;
    }

    y += 12.0f;

    drawTextSpaced(draw, gFonts.bodyBold, 10.0f,
        ImVec2(pos.x + pad, y), UiColor::muted, "RUTE PENCARIAN", 1.3f);
    y += 12.0f + 6.0f;

    if (!hasSearched) {
        drawText(draw, gFonts.body, 12.0f,
            ImVec2(pos.x + pad, y), UiColor::muted, "Belum ada pencarian.");
    }
    else if (isRbt) {
        for (const TraceStep& step : result.trace) {
            const char* label = step.direction == '^'
                ? "Root"
                : (step.direction == 'L' ? "-> Left" : "-> Right");

            drawText(draw, gFonts.body, 12.0f,
                ImVec2(pos.x + pad, y), UiColor::muted, label);

            std::string keyText = "[" + step.key + "]";
            drawText(draw, gFonts.bodyBold, 12.0f,
                ImVec2(pos.x + pad + 60.0f, y),
                step.black ? UiColor::soft : UiColor::pink, keyText);

            float keyWidth = calcText(gFonts.bodyBold, 12.0f, keyText).x;
            drawText(draw, gFonts.body, 10.0f,
                ImVec2(pos.x + pad + 60.0f + keyWidth + 6.0f, y + 1.0f),
                step.black ? UiColor::muted : UiColor::pink,
                step.black ? "(BLACK)" : "(RED)");

            y += 20.0f;
        }

        drawText(draw, gFonts.bodyBold, 12.0f,
            ImVec2(pos.x + pad, y),
            result.found ? UiColor::green : UiColor::danger,
            result.found ? "-> Found" : "-> Not found");
    }
    else {
        drawText(draw, gFonts.body, 12.0f,
            ImVec2(pos.x + pad, y), UiColor::muted,
            "hash(\"" + lastResolvedKey + "\") = bucket #" + std::to_string(result.bucketIndex));
        y += 20.0f;

        drawText(draw, gFonts.bodyBold, 12.0f,
            ImVec2(pos.x + pad, y),
            result.found ? UiColor::green : UiColor::danger,
            result.found
                ? "chain " + std::to_string(result.chainLength) + " -> Found"
                : "chain " + std::to_string(result.chainLength) + " -> Not found");
    }

    if (isRbt) {
        y += 20.0f;

        drawTextSpaced(draw, gFonts.bodyBold, 10.0f,
            ImVec2(pos.x + pad, y), UiColor::muted, "VISUALISASI POHON", 1.3f);
        y += 12.0f + 6.0f;

        drawTreeCanvas(engine, ImVec2(pos.x + pad, y), contentWidth, treeHeight);
    }

    return height;
}

void drawChip(
    const std::string& label,
    ImVec2 pos,
    float width,
    float height,
    bool& clicked
) {
    ImGui::SetCursorScreenPos(pos);
    ImGui::PushID(label.c_str());
    clicked = ImGui::InvisibleButton("##chip", ImVec2(width, height));
    bool hovered = ImGui::IsItemHovered();
    ImGui::PopID();

    if (hovered)
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 min = ImGui::GetItemRectMin();
    ImVec2 max = ImGui::GetItemRectMax();

    draw->AddRectFilled(min, max, hovered ? UiColor::green : UiColor::paperDark, 3.0f);
    draw->AddRect(min, max, hovered ? UiColor::green : UiColor::lineStrong, 3.0f, 1.0f);

    ImGui::PushFont(gFonts.bodyBold, 12.0f);
    drawTextCentered(
        draw, gFonts.bodyBold, 12.0f,
        min.x + width * 0.5f,
        min.y + (height - calcText(gFonts.bodyBold, 12.0f, label).y) * 0.5f,
        hovered ? UiColor::paperDark : UiColor::soft,
        label
    );
    ImGui::PopFont();
}

float drawAddTermCard(DictionaryEngine& engine, ImVec2 pos, float width) {
    static char termBuffer[128] = "";
    static char meaningBuffer[256] = "";
    static std::string addStatus;
    static bool addError = false;

    ImDrawList* draw = ImGui::GetWindowDrawList();

    float pad = 20.0f;
    float contentWidth = width - pad * 2.0f;
    float labelHeight = 14.0f;
    float inputHeight = 32.0f;
    float statusHeight = addStatus.empty() ? 0.0f : 22.0f;

    float height = pad + 12.0f + 8.0f
        + labelHeight + 4.0f + inputHeight + 10.0f
        + labelHeight + 4.0f + inputHeight + 12.0f
        + 34.0f
        + (addStatus.empty() ? 0.0f : 10.0f + statusHeight)
        + pad;

    float y = drawCardBase(pos, width, height);

    drawTextSpaced(draw, gFonts.bodyBold, 10.0f,
        ImVec2(pos.x + pad, y), UiColor::muted, "TAMBAH ISTILAH BARU", 1.3f);
    y += 12.0f + 8.0f;

    ImGui::PushStyleColor(ImGuiCol_FrameBg, UiColor::paperDark);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, UiColor::paperDark);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, UiColor::paperDark);
    ImGui::PushStyleColor(ImGuiCol_Border, UiColor::lineStrong);
    ImGui::PushStyleColor(ImGuiCol_Text, UiColor::ink);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, UiColor::muted);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 7.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);

    drawText(draw, gFonts.body, 11.0f, ImVec2(pos.x + pad, y), UiColor::muted, "Istilah");
    y += labelHeight + 4.0f;

    ImGui::SetCursorScreenPos(ImVec2(pos.x + pad, y));
    ImGui::SetNextItemWidth(contentWidth);
    ImGui::InputText("##newTerm", termBuffer, sizeof(termBuffer));
    y += inputHeight + 10.0f;

    drawText(draw, gFonts.body, 11.0f, ImVec2(pos.x + pad, y), UiColor::muted, "Arti");
    y += labelHeight + 4.0f;

    ImGui::SetCursorScreenPos(ImVec2(pos.x + pad, y));
    ImGui::SetNextItemWidth(contentWidth);
    ImGui::InputText("##newMeaning", meaningBuffer, sizeof(meaningBuffer));
    y += inputHeight + 12.0f;

    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(6);

    ImGui::PushFont(gFonts.bodyBold, 13.0f);
    const std::string buttonLabel = "Tambah Istilah";
    float buttonWidth = calcText(gFonts.bodyBold, 13.0f, buttonLabel).x + 32.0f;
    ImGui::PopFont();

    ImVec2 buttonMin(pos.x + pad, y);
    ImVec2 buttonMax(buttonMin.x + buttonWidth, y + 34.0f);

    ImGui::SetCursorScreenPos(buttonMin);
    bool clicked = ImGui::InvisibleButton("##addTerm", ImVec2(buttonWidth, 34.0f));
    bool hovered = ImGui::IsItemHovered();

    if (hovered)
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    draw->AddRectFilled(buttonMin, buttonMax, hovered ? UiColor::green : UiColor::paperDark);
    draw->AddRect(buttonMin, buttonMax, UiColor::green, 0.0f, 1.0f);

    ImGui::PushFont(gFonts.bodyBold, 13.0f);
    drawTextCentered(
        draw, gFonts.bodyBold, 13.0f,
        buttonMin.x + buttonWidth * 0.5f,
        buttonMin.y + (34.0f - calcText(gFonts.bodyBold, 13.0f, buttonLabel).y) * 0.5f,
        hovered ? UiColor::paperDark : UiColor::soft, buttonLabel);
    ImGui::PopFont();

    if (clicked) {
        std::string term = lowercase(trim(termBuffer));
        std::string meaning = trim(meaningBuffer);

        if (term.empty() || meaning.empty()) {
            addStatus = "Istilah dan arti wajib diisi.";
            addError = true;
        }
        else if (engine.eggs().contains(term)) {
            addStatus = "Itu kata rahasia Easter Egg, tidak bisa ditambahkan.";
            addError = true;
        }
        else if (engine.contains(term)) {
            addStatus = "Istilah sudah ada di kamus.";
            addError = true;
        }
        else if (!appendEntry(findDataPath(), term, meaning)) {
            addStatus = "Gagal menyimpan ke file kamus.";
            addError = true;
        }
        else {
            engine.insert(term, meaning);
            engine.finalize();

            const InsertStats& stats = engine.lastInsertStats();

            engine.search(term);
            hasSearched = true;
            lastQuery = term;
            lastResolvedKey = term;
            resultTitle = term;
            resultIngredients = "Arti: " + meaning;
            resultSteps = "Istilah baru ditambahkan ke kamus.";
            rememberQuery(term);
            std::snprintf(gSearchBuffer, sizeof(gSearchBuffer), "%s", term.c_str());

            if (engine.engine() == EngineType::RedBlackTree) {
                addStatus = "Ditambahkan. Insert fix-up: "
                    + std::to_string(stats.rotations) + " rotasi, "
                    + std::to_string(stats.recolors) + " recoloring.";
            }
            else {
                char loadFactorText[32];
                std::snprintf(loadFactorText, sizeof(loadFactorText), "%.2f",
                    engine.lastResult().loadFactor);

                addStatus = "Ditambahkan. Load factor " + std::string(loadFactorText) + ".";

                if (stats.rehashed) {
                    addStatus += " Rehash " + std::to_string(stats.oldBuckets)
                        + " -> " + std::to_string(stats.newBuckets) + " bucket.";
                }
            }

            addError = false;
            termBuffer[0] = '\0';
            meaningBuffer[0] = '\0';
        }
    }

    y += 34.0f;

    if (!addStatus.empty()) {
        y += 10.0f;

        std::vector<std::string> lines = wrapWords(gFonts.body, 11.0f, addStatus, contentWidth);
        float lineHeight = calcText(gFonts.body, 11.0f, "Ag").y;

        for (const std::string& line : lines) {
            drawText(draw, gFonts.body, 11.0f, ImVec2(pos.x + pad, y),
                addError ? UiColor::dangerSoft : UiColor::green, line);
            y += lineHeight;
        }
    }

    return height;
}

float drawGlossaryCard(DictionaryEngine& engine, ImVec2 pos, float width) {
    ImDrawList* draw = ImGui::GetWindowDrawList();

    float pad = 20.0f;
    float contentWidth = width - pad * 2.0f;
    float listHeight = 170.0f;

    float height = pad + 12.0f + 8.0f + 32.0f
        + (showGlossary ? 12.0f + listHeight : 0.0f)
        + pad;

    float y = drawCardBase(pos, width, height);

    drawTextSpaced(draw, gFonts.bodyBold, 10.0f,
        ImVec2(pos.x + pad, y), UiColor::muted, "DAFTAR ISTILAH", 1.3f);

    std::string countText = std::to_string(engine.size()) + " istilah";
    float countWidth = calcText(gFonts.body, 11.0f, countText).x;
    drawText(draw, gFonts.body, 11.0f,
        ImVec2(pos.x + width - pad - countWidth, y), UiColor::muted, countText);

    y += 12.0f + 8.0f;

    ImGui::PushFont(gFonts.bodyBold, 13.0f);
    std::string toggleLabel = showGlossary
        ? "Sembunyikan Daftar"
        : "Lihat Semua Istilah (" + std::to_string(engine.size()) + ")";
    float toggleWidth = calcText(gFonts.bodyBold, 13.0f, toggleLabel).x + 28.0f;
    ImGui::PopFont();

    ImVec2 toggleMin(pos.x + pad, y);
    ImVec2 toggleMax(toggleMin.x + toggleWidth, y + 32.0f);

    ImGui::SetCursorScreenPos(toggleMin);
    bool toggleClicked = ImGui::InvisibleButton("##glossaryToggle", ImVec2(toggleWidth, 32.0f));
    bool toggleHovered = ImGui::IsItemHovered();

    if (toggleHovered)
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    draw->AddRectFilled(toggleMin, toggleMax, toggleHovered ? UiColor::green : UiColor::paperDark);
    draw->AddRect(toggleMin, toggleMax, UiColor::green, 0.0f, 1.0f);

    ImGui::PushFont(gFonts.bodyBold, 13.0f);
    drawTextCentered(
        draw, gFonts.bodyBold, 13.0f,
        toggleMin.x + toggleWidth * 0.5f,
        toggleMin.y + (32.0f - calcText(gFonts.bodyBold, 13.0f, toggleLabel).y) * 0.5f,
        toggleHovered ? UiColor::paperDark : UiColor::soft,
        toggleLabel
    );
    ImGui::PopFont();

    if (toggleClicked)
        showGlossary = !showGlossary;

    y += 32.0f;

    if (showGlossary) {
        y += 12.0f;

        ImGui::PushStyleColor(ImGuiCol_ChildBg, UiColor::paperDark);
        ImGui::PushStyleColor(ImGuiCol_Border, UiColor::lineStrong);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 10.0f));

        ImGui::SetCursorScreenPos(ImVec2(pos.x + pad, y));

        if (ImGui::BeginChild("##glossaryList", ImVec2(contentWidth, listHeight), true)) {
            gPointerOverGlossary = ImGui::IsWindowHovered();

            float available = ImGui::GetContentRegionAvail().x;
            float chipHeight = 26.0f;
            float gap = 8.0f;
            float chipX = 0.0f;
            float chipY = 0.0f;

            for (const std::string& key : engine.publicKeys()) {
                ImGui::PushFont(gFonts.bodyBold, 12.0f);
                float textWidth = calcText(gFonts.bodyBold, 12.0f, key).x;
                ImGui::PopFont();

                float chipWidth = textWidth + 18.0f;

                if (chipX > 0.0f && chipX + chipWidth > available) {
                    chipX = 0.0f;
                    chipY += chipHeight + gap;
                }

                bool clicked = false;
                drawChip(key, ImVec2(ImGui::GetWindowPos().x + 10.0f + chipX,
                    ImGui::GetWindowPos().y + 10.0f + chipY),
                    chipWidth, chipHeight, clicked);

                if (clicked) {
                    gPendingQuery = key;
                    showGlossary = false;
                }

                chipX += chipWidth + gap;
            }

            ImGui::SetCursorPos(ImVec2(0.0f, chipY + chipHeight));
        }

        ImGui::EndChild();

        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor(2);
    }

    return height;
}

float drawHistoryCard(ImVec2 pos, float width) {
    ImDrawList* draw = ImGui::GetWindowDrawList();

    float pad = 20.0f;
    float contentWidth = width - pad * 2.0f;
    float chipHeight = 26.0f;
    float gap = 8.0f;

    int rows = 1;
    float chipX = 0.0f;

    std::vector<std::pair<std::string, float>> chips;

    for (const std::string& entry : searchHistory) {
        ImGui::PushFont(gFonts.bodyBold, 12.0f);
        float textWidth = calcText(gFonts.bodyBold, 12.0f, entry).x;
        ImGui::PopFont();

        float chipWidth = textWidth + 18.0f;

        if (chipX > 0.0f && chipX + chipWidth > contentWidth) {
            ++rows;
            chipX = 0.0f;
        }

        chips.push_back({entry, chipWidth});
        chipX += chipWidth + gap;
    }

    float height = pad + 12.0f + 8.0f
        + (searchHistory.empty()
            ? 18.0f
            : rows * chipHeight + (rows - 1) * gap)
        + pad;

    float y = drawCardBase(pos, width, height);

    drawTextSpaced(draw, gFonts.bodyBold, 10.0f,
        ImVec2(pos.x + pad, y), UiColor::muted, "RIWAYAT PENCARIAN", 1.3f);
    y += 12.0f + 8.0f;

    if (searchHistory.empty()) {
        drawText(draw, gFonts.body, 12.0f,
            ImVec2(pos.x + pad, y), UiColor::muted, "Belum ada riwayat.");
        return height;
    }

    float x = pos.x + pad;
    float rowY = y;

    for (const auto& chip : chips) {
        if (x > pos.x + pad && x + chip.second > pos.x + pad + contentWidth) {
            x = pos.x + pad;
            rowY += chipHeight + gap;
        }

        bool clicked = false;
        drawChip(chip.first, ImVec2(x, rowY), chip.second, chipHeight, clicked);

        if (clicked)
            gPendingQuery = chip.first;

        x += chip.second + gap;
    }

    return height;
}

void drawAboutModal() {
    if (!showAbout)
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

    ImGui::Begin("##aboutModal", nullptr, flags);

    ImDrawList* draw = ImGui::GetWindowDrawList();

    draw->AddRectFilled(ImVec2(0, 0), size, IM_COL32(5, 3, 17, 215));

    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        showAbout = false;

    float cardWidth = std::min(560.0f, size.x - 48.0f);
    float pad = 26.0f;
    float contentWidth = cardWidth - pad * 2.0f;

    std::string explanation =
        "Pencarian istilah dijalankan di atas struktur data buatan sendiri. "
        "Red-Black Tree menjaga tinggi pohon tetap seimbang sehingga pencarian "
        "selalu O(log n). Custom Hash Map memakai separate chaining dan rehashing "
        "saat load factor melebihi 0.75 untuk pencarian O(1) rata-rata.";

    std::string hint =
        "Beberapa kata rahasia tidak ada di kamus dan memicu layar Easter Egg. "
        "Coba: gg ez, one tap, boss fight, konami code, glitch, loot box, speedrun.";

    std::vector<std::string> explanationLines = wrapWords(gFonts.body, 14.0f, explanation, contentWidth);
    std::vector<std::string> hintLines = wrapWords(gFonts.body, 13.0f, hint, contentWidth);

    float lineHeight = calcText(gFonts.body, 14.0f, "Ag").y;
    float hintLineHeight = calcText(gFonts.body, 13.0f, "Ag").y;

    float cardHeight = pad
        + 12.0f + 8.0f
        + 34.0f + 4.0f
        + 20.0f + 12.0f
        + 16.0f + 8.0f
        + explanationLines.size() * lineHeight + 18.0f
        + 16.0f + 8.0f
        + hintLines.size() * hintLineHeight + 20.0f
        + 38.0f
        + pad;

    ImVec2 cardMin(
        (size.x - cardWidth) * 0.5f,
        std::max(20.0f, (size.y - cardHeight) * 0.5f));
    ImVec2 cardMax(cardMin.x + cardWidth, cardMin.y + cardHeight);

    drawShadowPanel(
        draw, cardMin, cardMax, 16.0f, ImVec2(8.0f, 8.0f),
        UiColor::shadow, UiColor::paper, UiColor::lineStrong, 2.0f
    );

    float y = cardMin.y + pad;

    drawTextSpaced(draw, gFonts.bodyBold, 10.0f,
        ImVec2(cardMin.x + pad, y), UiColor::green, "TENTANG APLIKASI", 1.4f);
    y += 12.0f + 8.0f;

    drawText(draw, gFonts.serif, 28.0f,
        ImVec2(cardMin.x + pad, y), UiColor::ink, "Gamers Assemble");
    y += 34.0f + 4.0f;

    drawText(draw, gFonts.body, 14.0f,
        ImVec2(cardMin.x + pad, y), UiColor::soft,
        "Kamus Istilah Gaming & Esports");
    y += 20.0f + 12.0f;

    drawText(draw, gFonts.bodyBold, 13.0f,
        ImVec2(cardMin.x + pad, y), UiColor::green,
        "Kelompok B2 - Struktur Data");
    y += 16.0f + 8.0f;

    for (const std::string& line : explanationLines) {
        drawText(draw, gFonts.body, 14.0f,
            ImVec2(cardMin.x + pad, y), UiColor::soft, line);
        y += lineHeight;
    }

    y += 18.0f;

    drawTextSpaced(draw, gFonts.bodyBold, 10.0f,
        ImVec2(cardMin.x + pad, y), UiColor::pink, "HINT EASTER EGG", 1.4f);
    y += 16.0f + 8.0f;

    for (const std::string& line : hintLines) {
        drawText(draw, gFonts.body, 13.0f,
            ImVec2(cardMin.x + pad, y), UiColor::muted, line);
        y += hintLineHeight;
    }

    y += 20.0f;

    ImGui::PushFont(gFonts.bodyBold, 13.0f);
    const std::string closeLabel = "TUTUP";
    float closeWidth = calcText(gFonts.bodyBold, 13.0f, closeLabel).x + 36.0f;
    ImGui::PopFont();

    ImVec2 closeMin(cardMin.x + pad, y);
    ImVec2 closeMax(closeMin.x + closeWidth, y + 38.0f);

    ImGui::SetCursorScreenPos(closeMin);
    bool closeClicked = ImGui::InvisibleButton("##aboutClose", ImVec2(closeWidth, 38.0f));
    bool closeHovered = ImGui::IsItemHovered();

    if (closeHovered)
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    draw->AddRectFilled(closeMin, closeMax, closeHovered ? UiColor::green : UiColor::pink, 4.0f);

    ImGui::PushFont(gFonts.bodyBold, 13.0f);
    drawTextCentered(
        draw, gFonts.bodyBold, 13.0f,
        closeMin.x + closeWidth * 0.5f,
        closeMin.y + (38.0f - calcText(gFonts.bodyBold, 13.0f, closeLabel).y) * 0.5f,
        UiColor::white, closeLabel
    );
    ImGui::PopFont();

    if (closeClicked)
        showAbout = false;

    ImGui::End();
    ImGui::PopStyleVar(3);
}

float drawEmptyStateCard(ImVec2 pos, float width) {
    ImDrawList* draw = ImGui::GetWindowDrawList();

    float pad = 26.0f;
    float contentWidth = width - pad * 2.0f;

    std::string title = "GG, istilah ini artinya apa?";
    std::string body =
        "Ketik istilah gaming atau esports di kolom pencarian, atau buka Daftar Istilah. "
        "Tekan tombol ? untuk panduan dan hint Easter Egg.";

    ImVec2 titleSize = calcText(gFonts.serif, 30.0f, title);
    std::vector<std::string> bodyLines = wrapWords(gFonts.body, 14.0f, body, contentWidth);
    float lineHeight = calcText(gFonts.body, 14.0f, "Ag").y;

    const char* chips[] = { "clutch", "smurf", "meta", "ping" };
    float chipHeight = 28.0f;
    float gap = 8.0f;

    float height = pad + titleSize.y + 10.0f
        + bodyLines.size() * lineHeight
        + 18.0f + chipHeight + pad;

    drawShadowPanel(
        draw, pos, ImVec2(pos.x + width, pos.y + height), 12.0f, ImVec2(6.0f, 6.0f),
        UiColor::shadow, UiColor::paper, UiColor::line, 1.0f
    );

    float y = pos.y + pad;

    drawText(draw, gFonts.serif, 30.0f, ImVec2(pos.x + pad, y), UiColor::ink, title);
    y += titleSize.y + 10.0f;

    for (const std::string& line : bodyLines) {
        drawText(draw, gFonts.body, 14.0f, ImVec2(pos.x + pad, y), UiColor::soft, line);
        y += lineHeight;
    }

    y += 18.0f;

    float x = pos.x + pad;

    for (const char* chip : chips) {
        ImGui::PushFont(gFonts.bodyBold, 12.0f);
        float chipWidth = calcText(gFonts.bodyBold, 12.0f, chip).x + 18.0f;
        ImGui::PopFont();

        bool clicked = false;
        drawChip(chip, ImVec2(x, y), chipWidth, chipHeight, clicked);

        if (clicked)
            gPendingQuery = chip;

        x += chipWidth + gap;
    }

    return height;
}

void drawPage(DictionaryEngine& engine) {
    ImGuiIO& io = ImGui::GetIO();

    gContentBottom = 0.0f;
    gPointerOverGlossary = false;

    float width = std::min(1180.0f, io.DisplaySize.x - 48.0f);
    float x = (io.DisplaySize.x - width) * 0.5f;
    float y = 24.0f - gScrollY;

    float brandHeight = drawBrandRow(ImVec2(x, y), width);
    y += brandHeight + 18.0f;

    float searchHeight = 0.0f;

    if (!showPanels) {
        float columnWidth = std::min(760.0f, io.DisplaySize.x - 48.0f);
        float columnX = (io.DisplaySize.x - columnWidth) * 0.5f;

        drawSearchBox(engine, ImVec2(columnX, y), columnWidth, searchHeight);

        float bottom = y + searchHeight + kCardGap;

        if (hasSearched)
            bottom += drawResultCard(ImVec2(columnX, bottom), columnWidth);
        else
            bottom += drawEmptyStateCard(ImVec2(columnX, bottom), columnWidth);

        gContentBottom = bottom;
    }
    else {
        bool wide = width >= 900.0f;
        float gap = 20.0f;
        float leftWidth = wide ? width * 0.56f : width;
        float rightX = x + leftWidth + gap;
        float rightWidth = width - leftWidth - gap;

        drawSearchBox(engine, ImVec2(x, y), leftWidth, searchHeight);

        float searchBottom = y + searchHeight;

        if (wide) {
            float leftY = searchBottom + kCardGap;
            float rightY = searchBottom + kCardGap;

            if (hasSearched)
                leftY += drawResultCard(ImVec2(x, leftY), leftWidth);
            else
                leftY += drawEmptyStateCard(ImVec2(x, leftY), leftWidth);

            rightY += drawInspectorCard(engine, ImVec2(rightX, rightY), rightWidth) + kCardGap;
            rightY += drawAddTermCard(engine, ImVec2(rightX, rightY), rightWidth) + kCardGap;
            rightY += drawGlossaryCard(engine, ImVec2(rightX, rightY), rightWidth) + kCardGap;
            rightY += drawHistoryCard(ImVec2(rightX, rightY), rightWidth);

            gContentBottom = std::max(leftY, rightY);
        }
        else {
            float y2 = searchBottom + kCardGap;

            if (hasSearched)
                y2 += drawResultCard(ImVec2(x, y2), width) + kCardGap;
            else
                y2 += drawEmptyStateCard(ImVec2(x, y2), width) + kCardGap;

            y2 += drawInspectorCard(engine, ImVec2(x, y2), width) + kCardGap;
            y2 += drawAddTermCard(engine, ImVec2(x, y2), width) + kCardGap;
            y2 += drawGlossaryCard(engine, ImVec2(x, y2), width) + kCardGap;
            y2 += drawHistoryCard(ImVec2(x, y2), width);

            gContentBottom = y2;
        }
    }

    gContentBottom += gScrollY;
    gMaxScroll = std::max(0.0f, gContentBottom - (io.DisplaySize.y - 24.0f));

    if (gMaxScroll > 0.0f) {
        ImDrawList* draw = ImGui::GetWindowDrawList();
        float trackX = io.DisplaySize.x - 10.0f;
        float trackTop = 8.0f;
        float trackBottom = io.DisplaySize.y - 8.0f;
        float trackHeight = trackBottom - trackTop;
        float thumbHeight = std::max(40.0f,
            trackHeight * std::min(1.0f, io.DisplaySize.y / gContentBottom));
        float progress = gMaxScroll > 0.0f ? gScrollY / gMaxScroll : 0.0f;
        float thumbTop = trackTop + (trackHeight - thumbHeight) * progress;

        draw->AddRectFilled(
            ImVec2(trackX, trackTop), ImVec2(trackX + 4.0f, trackBottom),
            IM_COL32(255, 255, 255, 20), 2.0f);
        draw->AddRectFilled(
            ImVec2(trackX, thumbTop), ImVec2(trackX + 4.0f, thumbTop + thumbHeight),
            IM_COL32(56, 255, 179, 120), 2.0f);
    }

    drawSuggestions();
}

void drawOverlay(DictionaryEngine& engine) {
    if (!showEgg)
        return;

    EggRegistry& registry = engine.eggs();
    EasterEgg* egg = registry.active();

    if (!egg) {
        showEgg = false;
        return;
    }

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

    ImU32 accent = egg->accent();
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

    double now = ImGui::GetTime();
    double elapsed = now - registry.activeSince();

    EggContext ctx;
    ctx.draw = draw;
    ctx.pos = ImVec2(0.0f, 0.0f);
    ctx.size = size;
    ctx.elapsed = elapsed;
    ctx.now = now;
    ctx.enterPressed = elapsed > 0.15 && ImGui::IsKeyPressed(ImGuiKey_Enter, false);

    // Combo membaca Enter dan timeout di sini; egg lain tidak melakukan apa-apa.
    egg->update(ctx);

    float contentWidth = std::min(680.0f, size.x - 44.0f);
    float centerX = size.x * 0.5f;

    std::string kickerText = egg->kicker();
    std::string displayTitle = egg->title();
    std::string displayArt = egg->art();
    std::string displayMessage = egg->message();

    ImGui::PushFont(gFonts.bodyBold, 12.0f);
    ImVec2 kickerSize = calcText(gFonts.bodyBold, 12.0f, kickerText);
    ImGui::PopFont();

    float titleFontSize = 56.0f;
    ImGui::PushFont(gFonts.serif, titleFontSize);
    ImVec2 titleSize = calcText(gFonts.serif, titleFontSize, displayTitle);

    if (titleSize.x > contentWidth) {
        titleFontSize = 56.0f * contentWidth / titleSize.x;
        titleSize = calcText(gFonts.serif, titleFontSize, displayTitle);
    }
    ImGui::PopFont();

    ImGui::PushFont(gFonts.mono, 30.0f);
    ImVec2 artSize = calcText(gFonts.mono, 30.0f, displayArt);
    ImGui::PopFont();

    ImGui::PushFont(gFonts.body, 16.0f);
    std::vector<std::string> messageLines = wrapWords(gFonts.body, 16.0f, displayMessage, contentWidth);
    float messageLineHeight = calcText(gFonts.body, 16.0f, "Ag").y;
    ImGui::PopFont();

    float messageHeight = messageLines.size() * messageLineHeight;

    float kickerY;
    float titleY;
    float artY = 0.0f;
    float messageY;

    if (egg->hasScene()) {
        registry.render(ctx);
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

    if (egg->glitchStyle()) {
        drawTextSpacedCentered(draw, gFonts.bodyBold, 12.0f, centerX - 3.0f, kickerY,
            kGlitchRed, kickerText, 2.4f);
        drawTextSpacedCentered(draw, gFonts.bodyBold, 12.0f, centerX + 3.0f, kickerY,
            kGlitchBlue, kickerText, 2.4f);
    }

    drawTextSpacedCentered(
        draw, gFonts.bodyBold, 12.0f, centerX, kickerY,
        egg->kickerColor(), kickerText, 2.4f
    );
    ImGui::PopFont();

    ImGui::PushFont(gFonts.serif, titleFontSize);

    if (egg->glitchStyle()) {
        static const float jitter[] = { 0.0f, 9.0f, -12.0f, 4.0f };
        float shift = stepped(elapsed, jitter, 4, 0.06) * 0.6f;

        drawTextCentered(draw, gFonts.serif, titleFontSize, centerX + shift - 6.0f, titleY, kGlitchRed, displayTitle);
        drawTextCentered(draw, gFonts.serif, titleFontSize, centerX + shift + 6.0f, titleY, kGlitchBlue, displayTitle);
        drawTextCentered(draw, gFonts.serif, titleFontSize, centerX + shift, titleY, UiColor::white, displayTitle);
    }
    else {
        drawTextCentered(draw, gFonts.serif, titleFontSize, centerX + 4.0f, titleY + 4.0f,
            IM_COL32(91, 61, 168, 150), displayTitle);
        drawTextCentered(draw, gFonts.serif, titleFontSize, centerX, titleY,
            egg->titleColor(), displayTitle);
    }

    ImGui::PopFont();

    if (!egg->hasScene()) {
        ImGui::PushFont(gFonts.mono, 30.0f);
        drawMultilineCentered(draw, gFonts.mono, 30.0f, centerX, artY, UiColor::yellow, displayArt);
        ImGui::PopFont();
    }

    ImGui::PushFont(gFonts.body, 16.0f);

    float lineY = messageY;

    for (const std::string& line : messageLines) {
        if (egg->glitchStyle()) {
            drawTextCentered(draw, gFonts.body, 16.0f, centerX - 3.0f, lineY, kGlitchRed, line);
            drawTextCentered(draw, gFonts.body, 16.0f, centerX + 3.0f, lineY, kGlitchBlue, line);
        }

        drawTextCentered(draw, gFonts.body, 16.0f, centerX, lineY, UiColor::soft, line);
        lineY += messageLineHeight;
    }
    ImGui::PopFont();

    float y;

    if (egg->hasScene())
        y = std::max(messageY + messageHeight + 18.0f, size.y * 0.96f - 40.0f);
    else
        y = messageY + messageHeight + 18.0f;

    egg->drawFooter(ctx, y);

    ImGui::End();
    ImGui::PopStyleVar(3);
}

}

void renderWebUi(DictionaryEngine& engine) {
    ImGuiIO& io = ImGui::GetIO();

    if (gEngineSwitchPending) {
        engine.setEngine(gPendingEngine);

        if (hasSearched && !lastResolvedKey.empty())
            engine.search(lastResolvedKey);

        gEngineSwitchPending = false;
    }

    if (!gPendingQuery.empty()) {
        std::snprintf(gSearchBuffer, sizeof(gSearchBuffer), "%s", gPendingQuery.c_str());
        performSearch(engine, gPendingQuery);
        gPendingQuery.clear();
        gSuggestionsVisible = false;
        gSuggestionIndex = -1;
    }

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

    const bool blockInput = showEgg || showAbout;

    if (blockInput) {
        gSuggestionsVisible = false;
        gSuggestionIndex = -1;
        ImGui::BeginDisabled();
    }

    if (!blockInput &&
        !gPointerOverGlossary &&
        ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) &&
        io.MouseWheel != 0.0f) {
        gScrollY = clampf(gScrollY - io.MouseWheel * 60.0f, 0.0f, gMaxScroll);
    }

    drawPage(engine);

    if (blockInput)
        ImGui::EndDisabled();

    ImGui::End();

    ImGui::PopStyleVar(3);

    if (gScrollY > gMaxScroll)
        gScrollY = gMaxScroll;

    drawAboutModal();
    drawOverlay(engine);
}
