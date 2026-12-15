#include "Eggs.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "DrawUtils.hpp"

// Semua logika gambar yang dulu ada di drawStage()/drawOverlay() WebUi.cpp
// dipindahkan ke method render() masing-masing class. Tampilan tidak diubah.

namespace {

ImVec2 stageMax(const EggContext& ctx) {
    return ImVec2(ctx.pos.x + ctx.size.x, ctx.pos.y + ctx.size.y);
}

float stageCenterX(const EggContext& ctx) {
    return ctx.pos.x + ctx.size.x * 0.5f;
}

float stageCenterY(const EggContext& ctx) {
    return ctx.pos.y + ctx.size.y * 0.5f;
}

}

// ---------------------------------------------------------------- clutch

ClutchEgg::ClutchEgg()
    : EasterEgg(
        "MISSION PASSED", "CLUTCH!", "★ RESPECT + ★",
        "Satu lawan tersisa. Tim menang di detik terakhir!", false) {}

void ClutchEgg::render(const EggContext& ctx) const {
    (void)ctx;
}

// ---------------------------------------------------------------- defeat

DefeatEgg::DefeatEgg()
    : EasterEgg(
        "MATCH RESULT", "DEFEAT", "GAME OVER",
        "Rage quit terdeteksi. Tarik napas, lalu coba lagi.", false) {}

void DefeatEgg::render(const EggContext& ctx) const {
    (void)ctx;
}

ImU32 DefeatEgg::accent() const { return UiColor::danger; }
ImU32 DefeatEgg::titleColor() const { return UiColor::danger; }
ImU32 DefeatEgg::kickerColor() const { return UiColor::danger; }

// ---------------------------------------------------------------- respawn

RespawnEgg::RespawnEgg()
    : EasterEgg(
        "CHECKPOINT", "PLAYER RESPAWN",
        "  ███  \n █ ● █ \n  █▀█  \n  ▀ ▀  ",
        "Karakter kembali! Kamu punya kesempatan kedua.", false) {}

void RespawnEgg::render(const EggContext& ctx) const {
    (void)ctx;
}

ImU32 RespawnEgg::accent() const { return UiColor::pink; }

// ---------------------------------------------------------------- reflex

ReflexEgg::ReflexEgg()
    : EasterEgg(
        "BONUS ROUND", "GANK INCOMING!", "TARGET LOCKED",
        "Kejar target dan tekan tombol HIT sebelum hitung mundur habis.", false) {}

void ReflexEgg::render(const EggContext& ctx) const {
    (void)ctx;
}

ImU32 ReflexEgg::accent() const { return UiColor::yellow; }

// ---------------------------------------------------------------- gg

GgEgg::GgEgg()
    : EasterEgg(
        "HIDDEN EASTER EGG", "GG EZ?", "┏(^0^)┛",
        "Victory dance terbuka. Jangan lupa tetap respect lawan.", false) {}

void GgEgg::render(const EggContext& ctx) const {
    (void)ctx;
}

// ---------------------------------------------------------------- headshot

HeadshotEgg::HeadshotEgg()
    : EasterEgg(
        "HIDDEN EASTER EGG", "ONE TAP!", "╾━╤デ╦︻",
        "Headshot sempurna! Akurasi +100.", true) {}

void HeadshotEgg::render(const EggContext& ctx) const {
    ImDrawList* draw = ctx.draw;
    ImVec2 pos = ctx.pos;
    ImVec2 max = stageMax(ctx);
    float cx = stageCenterX(ctx);
    float cy = stageCenterY(ctx);
    double elapsed = ctx.elapsed;

    draw->AddRectFilled(pos, max, IM_COL32(8, 8, 17, 255));

    float radius = std::min(ctx.size.x, ctx.size.y) * 0.36f;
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

// ---------------------------------------------------------------- boss

BossEgg::BossEgg()
    : EasterEgg(
        "HIDDEN EASTER EGG", "BOSS FIGHT", "  ▄═╤══ ◉",
        "Boss muncul! Siapkan strategi dan panggil party-mu.", false) {}

void BossEgg::render(const EggContext& ctx) const {
    (void)ctx;
}

ImU32 BossEgg::accent() const { return UiColor::danger; }
ImU32 BossEgg::titleColor() const { return UiColor::danger; }

// ---------------------------------------------------------------- konami

KonamiEgg::KonamiEgg()
    : EasterEgg(
        "HIDDEN EASTER EGG", "CHEAT CODE?", "↑ ↑ ↓ ↓ ← → ← →",
        "Kode rahasia ditemukan. Kamu benar-benar gamer sejati.", false) {}

void KonamiEgg::render(const EggContext& ctx) const {
    (void)ctx;
}

// ---------------------------------------------------------------- ultimate

UltimateEgg::UltimateEgg()
    : EasterEgg(
        "POWER UP", "ULTIMATE READY!", "✦ CHARGING ✦",
        "Energi penuh! Saatnya membalikkan keadaan.", true) {}

void UltimateEgg::render(const EggContext& ctx) const {
    ImDrawList* draw = ctx.draw;
    ImVec2 pos = ctx.pos;
    ImVec2 max = stageMax(ctx);
    float cx = stageCenterX(ctx);
    float cy = stageCenterY(ctx);
    double elapsed = ctx.elapsed;

    draw->AddCircleFilled(
        ImVec2(cx, pos.y + ctx.size.y * 0.55f),
        std::min(ctx.size.x, ctx.size.y) * 0.34f,
        IM_COL32(87, 60, 22, 90)
    );

    drawTextCentered(draw, gFonts.mono, 46.0f, cx, pos.y + 42.0f, UiColor::yellow, u8"▲");

    float barWidth = ctx.size.x * 0.8f;
    float barX = pos.x + ctx.size.x * 0.1f;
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

// ---------------------------------------------------------------- glitch

GlitchEgg::GlitchEgg()
    : EasterEgg(
        "SIGNAL LOST", "GLITCH!", "#@%&  SYSTEM ERROR  &%#@",
        "Realitas game sempat tersendat. Sinkronisasi ulang...", true) {}

void GlitchEgg::render(const EggContext& ctx) const {
    ImDrawList* draw = ctx.draw;
    ImVec2 pos = ctx.pos;
    ImVec2 max = stageMax(ctx);
    float cx = stageCenterX(ctx);
    float cy = stageCenterY(ctx);
    double elapsed = ctx.elapsed;

    static const ImVec2 shake[] = { {0, 0}, {18, -7}, {-22, 5}, {12, 9} };
    ImVec2 motion = shake[stepIndex(elapsed, 0.055, 4)];
    motion.x *= 0.6f;
    motion.y *= 0.6f;

    int noiseAlpha = 26 + 22 * stepIndex(elapsed, 0.2, 2);

    for (float ny = pos.y; ny < max.y; ny += 4.0f)
        draw->AddLine(ImVec2(pos.x, ny), ImVec2(max.x, ny),
            IM_COL32(255, 255, 255, noiseAlpha), 1.0f);

    float washWidth = ctx.size.x * 0.32f;
    draw->AddRectFilledMultiColor(
        ImVec2(pos.x, pos.y), ImVec2(pos.x + washWidth, max.y),
        IM_COL32(255, 0, 70, 70), IM_COL32(255, 0, 70, 0),
        IM_COL32(255, 0, 70, 0), IM_COL32(255, 0, 70, 70));
    draw->AddRectFilledMultiColor(
        ImVec2(max.x - washWidth, pos.y), ImVec2(max.x, max.y),
        IM_COL32(0, 160, 255, 0), IM_COL32(0, 160, 255, 70),
        IM_COL32(0, 160, 255, 70), IM_COL32(0, 160, 255, 0));

    static const float tearOffsets[] = { 0.0f, 0.09f, -0.12f, 0.06f };
    float tearX = stepped(elapsed, tearOffsets, 4, 0.06) * ctx.size.x;
    float tearTop = pos.y + ctx.size.y * 0.38f;
    float tearHeight = ctx.size.y * 0.13f;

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

    float sliceSize = clampf(ctx.size.x * 0.068f, 24.0f, 72.0f);
    float lineHeight = calcText(gFonts.mono, sliceSize, "Ag").y;
    float textTop = cy - lineHeight * 0.5f;
    float bandHeight = lineHeight / 8.0f;
    float slide = (stepIndex(elapsed, 0.06, 2) == 0 ? -0.03f : 0.04f) * ctx.size.x;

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

ImU32 GlitchEgg::titleColor() const { return UiColor::white; }
bool GlitchEgg::glitchStyle() const { return true; }

// ---------------------------------------------------------------- loot box

LootBoxEgg::LootBoxEgg()
    : EasterEgg(
        "MYSTERY DROP", "LOOT BOX", "?",
        "Peti terbuka! Hasil undianmu:", true) {}

void LootBoxEgg::onTrigger(double now) {
    EasterEgg::onTrigger(now);
    roll = (std::rand() % 100 < 8) ? 0 : 1; // 0 = common, 1 = legendary
}

void LootBoxEgg::render(const EggContext& ctx) const {
    ImDrawList* draw = ctx.draw;
    ImVec2 pos = ctx.pos;
    ImVec2 max = stageMax(ctx);
    float cx = stageCenterX(ctx);
    double elapsed = ctx.elapsed;

    ImU32 glow = (roll == 0)
        ? IM_COL32(81, 81, 92, 90)
        : IM_COL32(155, 116, 18, 90);
    draw->AddCircleFilled(
        ImVec2(cx, stageCenterY(ctx)),
        std::min(ctx.size.x, ctx.size.y) * 0.30f,
        glow
    );

    bool common = roll == 0;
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

// ---------------------------------------------------------------- pay to win

PayToWinEgg::PayToWinEgg()
    : EasterEgg(
        "MICROTRANSACTION", "PAY TO WIN", "Rp0",
        "Skill? Tidak perlu. Dompet yang menang.", true) {}

void PayToWinEgg::render(const EggContext& ctx) const {
    ImDrawList* draw = ctx.draw;
    ImVec2 pos = ctx.pos;
    ImVec2 max = stageMax(ctx);
    float cx = stageCenterX(ctx);
    float cy = stageCenterY(ctx);
    double elapsed = ctx.elapsed;

    for (int i = 0; i < 7; ++i) {
        float coinX = pos.x + ctx.size.x * (0.07f + static_cast<float>(i) * 0.13f);
        float coinY = pos.y - 30.0f + std::fmod(
            static_cast<float>(elapsed) * 170.0f + static_cast<float>(i) * 70.0f,
            ctx.size.y + 60.0f);
        drawTextCentered(draw, gFonts.bodyBold, 22.0f, coinX, coinY, UiColor::yellow, u8"●");
    }

    double progress = clampf(static_cast<float>(elapsed / 2.2), 0.0f, 1.0f);
    long long amount = static_cast<long long>(progress * 12500000.0);
    drawTextCentered(draw, gFonts.mono, 36.0f, cx, cy - 30.0f, UiColor::yellow, formatRupiah(amount));

    float buyer = clampf(static_cast<float>(elapsed / 2.2), 0.0f, 1.0f);
    float buyerSize = 18.0f + buyer * 26.0f;
    drawTextCentered(draw, gFonts.bodyBold, buyerSize, cx, max.y - 50.0f, UiColor::green, "PLAYER");
}

// ---------------------------------------------------------------- ace

AceEgg::AceEgg()
    : EasterEgg(
        "ROUND COMPLETE", "ACE!", "★★★★★",
        "Lima target, satu pemain. Satu ronde yang sempurna.", true) {}

void AceEgg::render(const EggContext& ctx) const {
    ImDrawList* draw = ctx.draw;
    ImVec2 pos = ctx.pos;
    float cx = stageCenterX(ctx);
    float cy = stageCenterY(ctx);
    double elapsed = ctx.elapsed;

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

// ---------------------------------------------------------------- wipe

WipeEgg::WipeEgg()
    : EasterEgg(
        "MATCH RESULT", "TEAM WIPED", "Coba lagi nanti.",
        "Seluruh tim tumbang. Atur strategi dan coba lagi.", true) {}

void WipeEgg::render(const EggContext& ctx) const {
    ImDrawList* draw = ctx.draw;
    ImVec2 pos = ctx.pos;
    ImVec2 max = stageMax(ctx);
    float cx = stageCenterX(ctx);
    double elapsed = ctx.elapsed;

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

// ---------------------------------------------------------------- speedrun

SpeedrunEgg::SpeedrunEgg()
    : EasterEgg(
        "SPLIT COMPLETE", "NEW WORLD RECORD!", "00:00.00",
        "Rekor baru! Bahkan loading screen belum selesai.", true) {}

void SpeedrunEgg::render(const EggContext& ctx) const {
    ImDrawList* draw = ctx.draw;
    ImVec2 pos = ctx.pos;
    ImVec2 max = stageMax(ctx);
    float cx = stageCenterX(ctx);
    double elapsed = ctx.elapsed;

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

    float runX = pos.x + static_cast<float>(clampf(static_cast<float>(elapsed / 2.2), 0.0f, 1.0f)) * ctx.size.x;
    drawText(draw, gFonts.mono, 28.0f, ImVec2(runX - 12.0f, max.y - 54.0f), UiColor::pink, u8"▶");

    if (elapsed >= 2.0) {
        const std::string record = "NEW WORLD RECORD!";
        float width = calcText(gFonts.bodyBold, 15.0f, record).x;
        drawText(draw, gFonts.bodyBold, 15.0f,
            ImVec2(max.x - 12.0f - width, max.y - 34.0f), UiColor::yellow, record);
    }
}

// ---------------------------------------------------------------- toxic

ToxicEgg::ToxicEgg()
    : EasterEgg(
        "CHAT ALERT", "TOXIC LOBBY", "MUTE ALL",
        "Chat sedang ramai. Kamu bisa membungkam semuanya.", true) {}

void ToxicEgg::onTrigger(double now) {
    EasterEgg::onTrigger(now);
    muted = false;
}

void ToxicEgg::render(const EggContext& ctx) const {
    ImDrawList* draw = ctx.draw;
    ImVec2 pos = ctx.pos;
    ImVec2 max = stageMax(ctx);
    float cx = stageCenterX(ctx);
    float cy = stageCenterY(ctx);
    double elapsed = ctx.elapsed;

    if (muted) {
        drawTextCentered(draw, gFonts.bodyBold, 24.0f, cx, cy - 12.0f, UiColor::green, "CHAT MUTED");
        return;
    }

    for (int i = 0; i < 4; ++i) {
        float bubbleX = pos.x + ctx.size.x * (0.12f + static_cast<float>(i) * 0.22f);
        float phase = std::fmod(
            static_cast<float>(elapsed) * 0.45f + static_cast<float>(i) * 0.25f,
            1.0f);
        float bubbleY = max.y - phase * ctx.size.y * 0.85f;
        draw->AddCircle(ImVec2(bubbleX, bubbleY), 8.0f, IM_COL32(56, 255, 179, 120), 0, 2.0f);
    }

    float chatWidth = std::min(ctx.size.x * 0.42f, 460.0f);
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

void ToxicEgg::drawFooter(const EggContext& ctx, float y) {
    float centerX = ctx.size.x * 0.5f;
    std::string label = muted ? "Chat dibisukan" : "Mute All";

    ImGui::PushFont(gFonts.bodyBold, 13.0f);
    float buttonWidth = calcText(gFonts.bodyBold, 13.0f, label).x + 36.0f;
    ImGui::PopFont();

    ImVec2 buttonMin(centerX - buttonWidth * 0.5f, y);
    ImVec2 buttonMax(buttonMin.x + buttonWidth, y + 40.0f);

    ImGui::SetCursorScreenPos(buttonMin);
    bool clicked = ImGui::InvisibleButton("##mute", ImVec2(buttonWidth, 40.0f));
    bool hovered = ImGui::IsItemHovered() && !muted;

    ctx.draw->AddRectFilled(buttonMin, buttonMax, muted ? UiColor::lineStrong : UiColor::green);
    ctx.draw->AddRect(buttonMin, buttonMax, UiColor::green, 0.0f, 2.0f);

    ImGui::PushFont(gFonts.bodyBold, 13.0f);
    drawTextCentered(
        ctx.draw, gFonts.bodyBold, 13.0f,
        centerX, y + (40.0f - calcText(gFonts.bodyBold, 13.0f, label).y) * 0.5f,
        muted ? UiColor::muted : UiColor::paperDark, label
    );
    ImGui::PopFont();

    if (clicked && !muted)
        muted = true;

    (void)hovered;
}

std::string ToxicEgg::message() const {
    if (muted)
        return "Chat dibisukan. Fokus ke permainan!";
    return EasterEgg::message();
}

ImU32 ToxicEgg::titleColor() const { return UiColor::green; }

// ---------------------------------------------------------------- combo

ComboEgg::ComboEgg()
    : EasterEgg(
        "INPUT COMBO", "COMBO x1", "ENTER!",
        "Tekan Enter berulang kali untuk membangun combo.", true) {}

void ComboEgg::onTrigger(double now) {
    EasterEgg::onTrigger(now);
    count = 1;
    lastAt = now;
    broken = false;
}

void ComboEgg::update(const EggContext& ctx) {
    if (ctx.enterPressed) {
        count = std::min(count + 1, 10);
        lastAt = ctx.now;
    }

    if (count > 1 && ctx.now - lastAt > 2.0) {
        count = 1;
        broken = true;
    }
}

void ComboEgg::render(const EggContext& ctx) const {
    ImDrawList* draw = ctx.draw;
    ImVec2 max = stageMax(ctx);
    float cx = stageCenterX(ctx);
    float cy = stageCenterY(ctx);

    ImU32 comboColor = (count >= 10) ? UiColor::danger : UiColor::ink;
    std::string label = "x" + std::to_string(count);
    float comboSize = 56.0f + static_cast<float>(count) * 4.0f;
    drawTextCentered(draw, gFonts.bodyBold, comboSize, cx, cy - comboSize * 0.5f, comboColor, label);

    if (count >= 10)
        drawTextCentered(draw, gFonts.bodyBold, 22.0f, cx, max.y - 40.0f, UiColor::pink, u8"* * *");
}

void ComboEgg::drawFooter(const EggContext& ctx, float y) {
    ImGui::PushFont(gFonts.body, 13.0f);
    drawTextCentered(
        ctx.draw, gFonts.body, 13.0f, ctx.size.x * 0.5f, y,
        UiColor::soft,
        "Tekan Enter untuk menaikkan combo. Jangan diam selama 2 detik!"
    );
    ImGui::PopFont();
}

std::string ComboEgg::title() const {
    if (count >= 10)
        return "UNSTOPPABLE!";
    return "COMBO x" + std::to_string(count);
}

std::string ComboEgg::message() const {
    if (count >= 10)
        return "Combo sempurna! Kamu tak terhentikan.";
    if (broken)
        return "Combo pecah! Tekan Enter lagi untuk mulai ulang.";
    return EasterEgg::message();
}
