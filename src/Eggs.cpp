#include "Eggs.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "DrawUtils.hpp"
#include "EggScene.hpp"

// Setiap class menggambar scene-nya sendiri lewat virtual dispatch.
// Koordinat memakai fraksi (0..1) ukuran jendela supaya rapi saat di-resize;
// detail kecil memakai Scene::px() yang ikut skala layar.
//
// Area aman scene: s.top() .. s.bottom(). Di atasnya ada kicker/judul/pesan,
// di bawahnya ada footer/tombol.

namespace {

using EggFx::Scene;

constexpr float kTwoPi = 6.28318530718f;

void crossMark(ImDrawList* draw, ImVec2 center, float size, ImU32 col, float thickness) {
    draw->AddLine(ImVec2(center.x - size, center.y - size),
                  ImVec2(center.x + size, center.y + size), col, thickness);
    draw->AddLine(ImVec2(center.x + size, center.y - size),
                  ImVec2(center.x - size, center.y + size), col, thickness);
}

void star(ImDrawList* draw, ImVec2 center, float radius, ImU32 col) {
    ImVec2 points[10];
    for (int i = 0; i < 10; ++i) {
        float angle = -kTwoPi * 0.25f + static_cast<float>(i) * kTwoPi / 10.0f;
        float r = (i % 2 == 0) ? radius : radius * 0.45f;
        points[i] = ImVec2(center.x + std::cos(angle) * r,
                           center.y + std::sin(angle) * r);
    }
    draw->AddConvexPolyFilled(points, 10, col);
}

// Chip HUD kecil dengan lebar mengikuti teks.
void hudChip(ImDrawList* draw, float scale, ImVec2 center, const std::string& text,
             ImU32 border, ImU32 textColor) {
    float fontSize = 15.0f * scale;
    ImVec2 textSize = calcText(gFonts.mono, fontSize, text);
    float w = textSize.x + 26.0f * scale;
    float h = textSize.y + 14.0f * scale;
    ImVec2 a(center.x - w * 0.5f, center.y - h * 0.5f);
    ImVec2 b(center.x + w * 0.5f, center.y + h * 0.5f);

    draw->AddRectFilled(a, b, IM_COL32(10, 10, 18, 220), h * 0.28f);
    draw->AddRect(a, b, border, h * 0.28f, 0, std::max(1.0f, scale));
    drawTextCentered(draw, gFonts.mono, fontSize, center.x,
                     center.y - textSize.y * 0.5f, textColor, text);
}

void barTrack(ImDrawList* draw, ImVec2 a, ImVec2 b, float fill,
              ImU32 track, ImU32 col, float rounding) {
    draw->AddRectFilled(a, b, track, rounding);
    float width = (b.x - a.x) * clampf(fill, 0.0f, 1.0f);
    if (width > 1.0f)
        draw->AddRectFilled(a, ImVec2(a.x + width, b.y), col, rounding);
}

}

// ---------------------------------------------------------------- clutch

ClutchEgg::ClutchEgg()
    : EasterEgg(
        "MISSION PASSED", "CLUTCH!",
        "Satu lawan tersisa. Tim menang di detik terakhir!") {}

void ClutchEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    s.backdrop(IM_COL32(12, 14, 26, 255), IM_COL32(4, 5, 12, 255));

    ImDrawList* d = s.draw;
    float t = s.t();
    float floorY = s.bottom() - s.height() * 0.14f;

    // Satu putaran: musuh dieliminasi satu per satu lalu scene diulang.
    const float period = 3.2f;
    float cycle = std::fmod(t, period);

    d->AddRectFilled(ImVec2(s.x(0.0f), floorY), s.max(), IM_COL32(7, 8, 16, 255));
    d->AddLine(ImVec2(s.left(), floorY), ImVec2(s.right(), floorY),
               IM_COL32(150, 96, 190, 110), std::max(1.0f, s.scale));

    for (int i = 0; i < 11; ++i) {
        float fx = (static_cast<float>(i) - 5.0f) * 0.09f + 0.5f;
        d->AddLine(ImVec2(s.midX(), floorY), ImVec2(s.x(fx), s.max().y),
                   IM_COL32(90, 60, 140, 38), std::max(1.0f, s.scale));
    }

    // Titik asal tembakan pemain di sisi kanan arena.
    ImVec2 muzzle(s.right() - s.width() * 0.02f, s.bottom() - s.height() * 0.19f);

    const int count = 5;
    float figureH = s.height() * 0.42f;
    float spacing = s.width() / static_cast<float>(count);
    float killBase = 0.70f;
    float killStep = 0.24f;
    int killed = 0;

    for (int i = 0; i < count; ++i) {
        float cx = s.left() + spacing * (static_cast<float>(i) + 0.5f);
        float killAt = killBase + static_cast<float>(i) * killStep;
        float age = cycle - killAt;
        bool dead = age >= 0.0f;
        float dissolve = dead ? clampf(age / 0.38f, 0.0f, 1.0f) : 0.0f;
        if (dead)
            ++killed;

        if (dissolve < 1.0f) {
            EggFx::shadow(d, ImVec2(cx, floorY + s.px(2.0f)), figureH * 0.15f,
                          IM_COL32(0, 0, 0, static_cast<int>(110.0f * (1.0f - dissolve))));

            EggFx::FigureStyle style;
            style.bob = dead ? 0.0f
                             : std::sin(cycle * 2.2f + static_cast<float>(i)) * 0.012f;
            style.accent = dead ? 0 : EggFx::fade(IM_COL32(255, 214, 235, 200),
                                                  1.0f - dissolve);

            ImU32 body = dead ? IM_COL32(255, 120, 170, 255)
                              : IM_COL32(214, 88, 132, 255);
            EggFx::figure(d, ImVec2(cx, floorY - dissolve * figureH * 0.12f),
                          figureH * (1.0f - 0.45f * dissolve),
                          EggFx::fade(body, 1.0f - dissolve), style);
        }

        ImVec2 head(cx, floorY - figureH * 0.855f);
        if (age >= 0.0f && age < 0.24f) {
            float k = 1.0f - age / 0.24f;
            d->AddLine(muzzle, head, EggFx::fade(IM_COL32(255, 246, 200, 255), k),
                       std::max(1.5f, 2.0f * s.scale));
            d->AddCircleFilled(muzzle, s.px(8.0f) * k,
                               EggFx::fade(UiColor::yellow, k));
            d->AddCircleFilled(head, s.px(10.0f) * k,
                               EggFx::fade(IM_COL32(255, 255, 255, 255), k * 0.8f));
            EggFx::burst(d, head, age / 0.34f, s.px(3.0f), s.px(56.0f), 14,
                         UiColor::danger, s.scale, i * 17);
        }

        if (dead) {
            float k = clampf(age / 0.20f, 0.0f, 1.0f);
            d->AddEllipse(ImVec2(cx, floorY + s.px(1.0f)),
                          ImVec2(figureH * 0.16f, figureH * 0.045f),
                          EggFx::fade(UiColor::danger, k * 0.55f), 0.0f, 24,
                          std::max(1.0f, s.scale));
            crossMark(d, ImVec2(cx, floorY - figureH * 0.26f), s.px(9.0f),
                      EggFx::fade(UiColor::danger, k), std::max(2.0f, 2.5f * s.scale));
        }
    }

    float remain = clampf(1.0f - cycle / 2.10f, 0.0f, 1.0f);
    char clock[32];
    std::snprintf(clock, sizeof(clock), "%04.1fs", remain * 9.9f);
    hudChip(d, s.scale,
            ImVec2(s.left() + s.width() * 0.09f, s.top() + s.height() * 0.09f),
            clock, UiColor::danger, UiColor::yellow);

    char left[32];
    std::snprintf(left, sizeof(left), "%d ENEMY", count - killed);
    hudChip(d, s.scale,
            ImVec2(s.right() - s.width() * 0.10f, s.top() + s.height() * 0.09f),
            left, IM_COL32(150, 120, 200, 255), UiColor::soft);

    hudChip(d, s.scale, ImVec2(s.midX(), s.top() + s.height() * 0.09f),
            "1  v  " + std::to_string(count), UiColor::pink, UiColor::pink);

    float hudY = s.bottom() - s.height() * 0.045f;
    float hp = EggFx::lerp(1.0f, 0.13f, clampf(cycle / 1.85f, 0.0f, 1.0f));

    drawText(d, gFonts.mono, s.px(11.0f), ImVec2(s.left(), hudY - s.px(15.0f)),
             UiColor::muted, "HEALTH");
    barTrack(d, ImVec2(s.left(), hudY),
             ImVec2(s.left() + s.width() * 0.20f, hudY + s.px(9.0f)), hp,
             IM_COL32(40, 30, 56, 255),
             hp < 0.3f ? UiColor::danger : UiColor::green, s.px(3.0f));

    drawText(d, gFonts.mono, s.px(11.0f),
             ImVec2(s.right() - s.width() * 0.11f, hudY - s.px(15.0f)),
             UiColor::muted, "AMMO");
    drawText(d, gFonts.mono, s.px(13.0f),
             ImVec2(s.right() - s.width() * 0.11f, hudY),
             UiColor::soft, "12 / 30");

    if (killed >= count) {
        float age = cycle - (killBase + static_cast<float>(count - 1) * killStep);
        float pop = EggFx::easeOutBack(clampf(age / 0.45f, 0.0f, 1.0f));
        float pulse = 0.5f + 0.5f * std::sin(cycle * 5.0f);

        EggFx::glow(d, ImVec2(s.midX(), floorY), s.width() * 0.22f,
                    EggFx::fade(UiColor::green, 0.06f + 0.05f * pulse), 3);

        float size = s.px(24.0f) * (0.85f + 0.15f * pop);
        drawTextCentered(d, gFonts.bodyBold, size, s.midX(),
                         floorY - s.height() * 0.26f,
                         EggFx::fade(UiColor::green, clampf(pop, 0.0f, 1.0f)),
                         "MISSION PASSED");

        EggFx::burst(d, ImVec2(s.midX(), floorY - s.height() * 0.20f),
                     clampf(age / 1.2f, 0.0f, 1.0f), s.px(30.0f),
                     s.width() * 0.24f, 22, UiColor::green, s.scale, 13);
    }
}

// ---------------------------------------------------------------- defeat

DefeatEgg::DefeatEgg()
    : EasterEgg(
        "MATCH RESULT", "DEFEAT",
        "Rage quit terdeteksi. Tarik napas, lalu coba lagi.") {}

ImU32 DefeatEgg::accent() const { return UiColor::danger; }
ImU32 DefeatEgg::titleColor() const { return UiColor::danger; }
ImU32 DefeatEgg::kickerColor() const { return UiColor::danger; }

void DefeatEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    s.backdrop(IM_COL32(22, 8, 14, 255), IM_COL32(6, 4, 8, 255));

    ImDrawList* d = s.draw;
    float t = s.t();

    ImVec2 a(s.x(0.10f), s.top() + s.height() * 0.05f);
    ImVec2 b(s.x(0.90f), a.y + s.height() * 0.62f);

    d->AddRectFilled(a, b, IM_COL32(9, 9, 14, 240), s.px(6.0f));
    d->AddRect(a, b, IM_COL32(140, 46, 70, 210), s.px(6.0f), 0, 1.5f * s.scale);

    for (int i = 1; i < 6; ++i) {
        float gy = EggFx::lerp(a.y, b.y, static_cast<float>(i) / 6.0f);
        d->AddLine(ImVec2(a.x + s.px(10.0f), gy), ImVec2(b.x - s.px(10.0f), gy),
                   IM_COL32(70, 40, 60, 90), 1.0f);
    }
    for (int i = 1; i < 10; ++i) {
        float gx = EggFx::lerp(a.x + s.px(10.0f), b.x - s.px(10.0f),
                               static_cast<float>(i) / 10.0f);
        d->AddLine(ImVec2(gx, a.y + s.px(10.0f)), ImVec2(gx, b.y - s.px(10.0f)),
                   IM_COL32(70, 40, 60, 60), 1.0f);
    }

    float alive = 1.0f - clampf((t - 1.05f) / 0.30f, 0.0f, 1.0f);
    float baseY = a.y + (b.y - a.y) * 0.56f;
    float amp = (b.y - a.y) * 0.30f;
    float left = a.x + s.px(18.0f);
    float rightEdge = b.x - s.px(18.0f);

    d->AddLine(ImVec2(left, baseY), ImVec2(rightEdge, baseY),
               EggFx::fade(UiColor::danger, 1.0f - alive), 2.0f * s.scale);

    ImVec2 prev(left, baseY);
    const int segments = 150;

    for (int i = 1; i <= segments; ++i) {
        float f = static_cast<float>(i) / static_cast<float>(segments);
        float px = EggFx::lerp(left, rightEdge, f);
        float u = std::fmod(f * 5.0f - t * 0.55f, 1.0f);
        if (u < 0.0f)
            u += 1.0f;

        float beat = 0.0f;
        if (u < 0.06f) beat = -0.12f;
        else if (u < 0.10f) beat = 0.62f;
        else if (u < 0.16f) beat = -0.34f;
        else if (u < 0.24f) beat = 0.14f;

        ImVec2 point(px, baseY - beat * amp * alive);
        d->AddLine(prev, point, EggFx::fade(UiColor::green, alive), 2.2f * s.scale);
        prev = point;
    }

    if (std::fmod(t, 1.0f) < 0.55f)
        d->AddCircleFilled(ImVec2(rightEdge, alive > 0.5f ? prev.y : baseY),
                           s.px(3.5f), UiColor::green);

    drawText(d, gFonts.mono, s.px(12.0f), ImVec2(a.x + s.px(14.0f), a.y + s.px(10.0f)),
             UiColor::muted, "VITALS");

    std::string bpm = alive > 0.5f ? "BPM 128" : "BPM 0";
    ImVec2 bpmSize = calcText(gFonts.mono, s.px(12.0f), bpm);
    drawText(d, gFonts.mono, s.px(12.0f),
             ImVec2(b.x - s.px(14.0f) - bpmSize.x, a.y + s.px(10.0f)),
             alive > 0.5f ? UiColor::green : UiColor::danger, bpm);

    float barY = b.y + s.height() * 0.06f;
    float hp = 1.0f - clampf((t - 0.20f) / 1.0f, 0.0f, 1.0f);
    drawText(d, gFonts.mono, s.px(13.0f), ImVec2(a.x, barY - s.px(18.0f)),
             UiColor::muted, "HP");
    barTrack(d, ImVec2(a.x, barY), ImVec2(b.x, barY + s.px(12.0f)), hp,
             IM_COL32(40, 26, 34, 255),
             hp <= 0.0f ? UiColor::danger : UiColor::dangerSoft, s.px(3.0f));

    std::string hpText = std::to_string(static_cast<int>(hp * 100.0f)) + " / 100";
    ImVec2 hpSize = calcText(gFonts.mono, s.px(13.0f), hpText);
    drawText(d, gFonts.mono, s.px(13.0f),
             ImVec2(b.x - hpSize.x, barY + s.px(16.0f)), UiColor::dangerSoft, hpText);

    float crack = clampf((t - 1.20f) / 0.65f, 0.0f, 1.0f);
    if (crack > 0.0f) {
        ImVec2 center((a.x + b.x) * 0.5f, b.y - s.px(10.0f));
        d->PushClipRect(a, b, true);
        for (int i = 0; i < 9; ++i) {
            float angle = kTwoPi * static_cast<float>(i) / 9.0f
                + EggFx::hash01(i * 3) * 0.7f;
            ImVec2 point = center;
            for (int seg = 0; seg < 4; ++seg) {
                float jitter = (EggFx::hash01(i * 31 + seg * 7) - 0.5f) * 0.55f;
                float dist = EggFx::lerp(s.px(14.0f), s.px(150.0f), crack)
                    * (0.28f + 0.24f * static_cast<float>(seg));
                ImVec2 next(center.x + std::cos(angle + jitter) * dist,
                            center.y + std::sin(angle + jitter) * dist * 0.75f);
                d->AddLine(point, next,
                           EggFx::fade(IM_COL32(240, 230, 255, 255), 0.30f + 0.55f * crack),
                           std::max(1.0f, s.scale));
                point = next;
            }
        }
        d->PopClipRect();
    }

    if (t > 1.35f) {
        float pop = EggFx::easeOutBack(clampf((t - 1.35f) / 0.35f, 0.0f, 1.0f));
        float size = s.px(66.0f) * (0.7f + 0.3f * pop);
        drawTextCentered(d, gFonts.bodyBold, size, s.midX(), baseY - size * 0.62f,
                         EggFx::fade(UiColor::danger, clampf(pop, 0.0f, 1.0f)), "K.O.");
    }
}
// ---------------------------------------------------------------- respawn

RespawnEgg::RespawnEgg()
    : EasterEgg(
        "CHECKPOINT", "PLAYER RESPAWN",
        "Karakter kembali! Kamu punya kesempatan kedua.") {}

ImU32 RespawnEgg::accent() const { return UiColor::pink; }

void RespawnEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    s.backdrop(IM_COL32(8, 14, 30, 255), IM_COL32(4, 5, 16, 255));

    ImDrawList* d = s.draw;
    float t = s.t();
    float padY = s.bottom() - s.height() * 0.07f;
    float padW = s.width() * 0.17f;

    for (int i = 0; i < 3; ++i) {
        float phase = std::fmod(t * 0.55f + static_cast<float>(i) / 3.0f, 1.0f);
        float radius = padW * (0.35f + phase * 1.05f);
        d->AddEllipse(ImVec2(s.midX(), padY), ImVec2(radius, radius * 0.26f),
                      EggFx::fade(UiColor::pink, (1.0f - phase) * 0.9f),
                      0.0f, 40, std::max(1.0f, 1.6f * s.scale));
    }
    d->AddEllipseFilled(ImVec2(s.midX(), padY), ImVec2(padW * 0.55f, padW * 0.15f),
                        IM_COL32(255, 63, 210, 55), 0.0f, 40);

    float beamW = padW * 0.62f;
    d->AddRectFilledMultiColor(
        ImVec2(s.midX() - beamW, s.top() + s.height() * 0.02f),
        ImVec2(s.midX() + beamW, padY),
        IM_COL32(255, 63, 210, 0), IM_COL32(255, 63, 210, 0),
        IM_COL32(255, 63, 210, 46), IM_COL32(255, 63, 210, 46));

    float poleX = s.x(0.80f);
    float poleTop = padY - s.height() * 0.26f;
    d->AddLine(ImVec2(poleX, padY), ImVec2(poleX, poleTop),
               IM_COL32(180, 170, 210, 230), std::max(1.0f, 2.0f * s.scale));
    float wave = std::sin(t * 4.5f) * s.px(5.0f);
    d->AddTriangleFilled(
        ImVec2(poleX, poleTop + s.px(2.0f)),
        ImVec2(poleX + s.px(46.0f) + wave, poleTop + s.px(16.0f)),
        ImVec2(poleX, poleTop + s.px(30.0f)), UiColor::green);

    float figH = s.height() * 0.62f;
    float reveal = EggFx::easeOutCubic(clampf((t - 0.40f) / 0.85f, 0.0f, 1.0f));
    float cutY = padY - figH * reveal;

    for (int i = 0; i < 16; ++i) {
        float local = clampf((t - 0.25f - static_cast<float>(i) * 0.025f) / 0.9f,
                             0.0f, 1.0f);
        if (local <= 0.0f || local >= 1.0f)
            continue;

        float startX = s.midX() + (EggFx::hash01(i * 3) - 0.5f) * s.width() * 0.75f;
        float startY = s.top() + EggFx::hash01(i * 7) * s.height() * 0.85f;
        float targetX = s.midX() + (EggFx::hash01(i * 11) - 0.5f) * figH * 0.22f;
        float targetY = padY - figH * (0.18f + EggFx::hash01(i * 13) * 0.68f);
        float p = EggFx::easeOutCubic(local);
        float px = EggFx::lerp(startX, targetX, p);
        float py = EggFx::lerp(startY, targetY, p);
        float size = s.px(3.5f + EggFx::hash01(i * 17) * 3.0f) * (1.0f - p * 0.4f);
        d->AddRectFilled(ImVec2(px - size, py - size),
                         ImVec2(px + size, py + size),
                         EggFx::fade(UiColor::pink, 1.0f - p));
    }

    if (reveal > 0.0f) {
        d->PushClipRect(ImVec2(s.origin.x, cutY), ImVec2(s.max().x, padY), true);
        EggFx::FigureStyle style;
        style.accent = IM_COL32(255, 255, 255, 200);
        EggFx::figure(d, ImVec2(s.midX(), padY), figH,
                      IM_COL32(120, 235, 205, 235), style);
        d->PopClipRect();

        if (reveal < 0.995f) {
            d->AddLine(ImVec2(s.midX() - figH * 0.30f, cutY),
                       ImVec2(s.midX() + figH * 0.30f, cutY), UiColor::green,
                       std::max(1.0f, 2.0f * s.scale));
            d->AddRectFilled(ImVec2(s.midX() - figH * 0.32f, cutY - s.px(6.0f)),
                             ImVec2(s.midX() + figH * 0.32f, cutY),
                             IM_COL32(56, 255, 179, 40));
        }
    }

    int number = t < 0.55f ? 3 : (t < 1.05f ? 2 : (t < 1.55f ? 1 : 0));
    std::string label = number > 0 ? std::to_string(number) : "GO";
    ImU32 labelColor = number > 0 ? UiColor::yellow : UiColor::green;

    drawTextCentered(d, gFonts.bodyBold, s.px(70.0f), s.x(0.17f),
                     s.midY() - s.px(38.0f), labelColor, label);
    drawTextCentered(d, gFonts.mono, s.px(11.0f), s.x(0.17f),
                     s.midY() + s.px(40.0f), UiColor::muted,
                     number > 0 ? "RESPAWN IN" : "CHECKPOINT");

    if (t > 1.55f) {
        float pulse = 0.5f + 0.5f * std::sin(t * 5.0f);
        EggFx::glow(d, ImVec2(s.midX(), padY - figH * 0.45f), figH * 0.42f,
                    EggFx::fade(UiColor::green, 0.10f + 0.06f * pulse), 4);
    }
}
// ---------------------------------------------------------------- reflex

ReflexEgg::ReflexEgg()
    : EasterEgg(
        "BONUS ROUND", "GANK INCOMING!",
        "Target muncul satu per satu. Crosshair mengunci dan menembak.") {}

ImU32 ReflexEgg::accent() const { return UiColor::yellow; }

void ReflexEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    s.backdrop(IM_COL32(24, 18, 6, 255), IM_COL32(7, 6, 2, 255));

    ImDrawList* d = s.draw;
    float t = s.t();

    // Arena kotak tipis supaya target terlihat berada di dalam latihan.
    d->AddRect(ImVec2(s.left(), s.top()), ImVec2(s.right(), s.bottom()),
               IM_COL32(120, 92, 30, 90), s.px(6.0f), 0, std::max(1.0f, s.scale));
    for (int i = 1; i < 6; ++i) {
        float gx = EggFx::lerp(s.left(), s.right(), static_cast<float>(i) / 6.0f);
        float gy = EggFx::lerp(s.top(), s.bottom(), static_cast<float>(i) / 6.0f);
        d->AddLine(ImVec2(gx, s.top()), ImVec2(gx, s.bottom()),
                   IM_COL32(120, 92, 30, 26), 1.0f);
        d->AddLine(ImVec2(s.left(), gy), ImVec2(s.right(), gy),
                   IM_COL32(120, 92, 30, 26), 1.0f);
    }

    static const float targetX[5] = { 0.20f, 0.46f, 0.74f, 0.35f, 0.66f };
    static const float targetY[5] = { 0.46f, 0.34f, 0.44f, 0.66f, 0.70f };

    const float appearBase = 0.28f;
    const float step = 0.31f;
    const float hitDelay = 0.17f;

    int crossIndex = 0;
    float crossStart = 0.0f;
    for (int i = 0; i < 5; ++i) {
        float appear = appearBase + static_cast<float>(i) * step;
        if (t >= appear) {
            crossIndex = i;
            crossStart = appear;
        }
    }

    int previous = std::max(0, crossIndex - 1);
    float move = EggFx::easeOutCubic(clampf((t - crossStart) / 0.10f, 0.0f, 1.0f));
    ImVec2 cursor(
        EggFx::lerp(s.x(targetX[previous]), s.x(targetX[crossIndex]), move),
        EggFx::lerp(s.y(targetY[previous]), s.y(targetY[crossIndex]), move));

    int hits = 0;

    for (int i = 0; i < 5; ++i) {
        float appear = appearBase + static_cast<float>(i) * step;
        if (t < appear)
            continue;

        float hitAt = appear + hitDelay;
        float age = t - hitAt;
        bool dead = age >= 0.0f;
        if (dead)
            ++hits;

        ImVec2 c(s.x(targetX[i]), s.y(targetY[i]));
        float pop = EggFx::easeOutBack(clampf((t - appear) / 0.16f, 0.0f, 1.0f));
        float radius = s.px(32.0f) * pop;

        if (dead)
            radius *= 1.0f - 0.12f * clampf(age / 0.3f, 0.0f, 1.0f);

        ImU32 ringColor = dead ? IM_COL32(96, 82, 60, 255) : UiColor::danger;
        d->AddCircleFilled(c, radius, IM_COL32(18, 14, 6, 235), 0);
        d->AddCircle(c, radius, ringColor, 0, std::max(1.5f, 2.0f * s.scale));
        d->AddCircleFilled(c, radius * 0.46f,
                           dead ? IM_COL32(70, 58, 40, 255)
                                : IM_COL32(238, 238, 245, 240), 0);
        d->AddCircleFilled(c, std::max(s.px(4.0f), 2.0f),
                           dead ? IM_COL32(120, 100, 80, 255) : UiColor::danger);

        if (dead) {
            crossMark(d, c, radius * 0.55f, EggFx::fade(UiColor::danger, 0.9f),
                      std::max(1.5f, 2.0f * s.scale));
            EggFx::burst(d, c, age / 0.38f, s.px(6.0f), s.px(58.0f), 14,
                         UiColor::yellow, s.scale, i * 9);

            if (age < 0.55f) {
                float rise = clampf(age / 0.55f, 0.0f, 1.0f);
                char text[16];
                std::snprintf(text, sizeof(text), "+0.%02ds",
                              static_cast<int>(10 + EggFx::hash01(i * 7) * 8.0f));
                drawTextCentered(d, gFonts.mono, s.px(13.0f), c.x,
                                 c.y - radius - s.px(12.0f) - rise * s.px(26.0f),
                                 EggFx::fade(UiColor::yellow, 1.0f - rise), text);
            }
        }
        else {
            float lock = clampf((t - appear) / 0.10f, 0.0f, 1.0f);
            float pulse = 0.65f + 0.35f * std::sin(t * 9.0f);
            float box = radius * (1.55f - 0.25f * lock);
            EggFx::brackets(d, ImVec2(c.x - box, c.y - box),
                            ImVec2(c.x + box, c.y + box),
                            EggFx::fade(UiColor::yellow, pulse), box * 0.5f,
                            std::max(1.0f, 1.6f * s.scale));
        }
    }

    // Garis tembak sekejap saat crosshair berpindah.
    if (t >= appearBase && t - crossStart < 0.08f && crossIndex > 0) {
        float k = 1.0f - (t - crossStart) / 0.08f;
        d->AddLine(ImVec2(s.x(targetX[previous]), s.y(targetY[previous])), cursor,
                   EggFx::fade(UiColor::pink, k), std::max(1.0f, 1.5f * s.scale));
    }

    EggFx::crosshair(d, cursor, s.px(22.0f),
                     EggFx::fade(UiColor::white, 0.9f),
                     std::max(1.0f, 1.4f * s.scale), s.px(7.0f));

    // Gauge reaksi di bawah arena.
    float gaugeY = s.bottom() - s.height() * 0.045f;
    float segW = std::min(s.width() * 0.055f, s.px(64.0f));
    float gap = segW * 0.16f;
    float totalW = segW * 5.0f + gap * 4.0f;
    float startX = s.midX() - totalW * 0.5f;

    for (int i = 0; i < 5; ++i) {
        ImVec2 a(startX + static_cast<float>(i) * (segW + gap), gaugeY);
        ImVec2 b(a.x + segW, gaugeY + s.px(8.0f));
        bool filled = i < hits;
        d->AddRectFilled(a, b, filled ? UiColor::yellow : IM_COL32(52, 44, 26, 255),
                         s.px(2.0f));
    }

    drawTextCentered(d, gFonts.mono, s.px(10.0f), s.midX(), gaugeY - s.px(15.0f),
                     UiColor::muted, "REACTION");

    if (hits >= 5) {
        float pulse = 0.5f + 0.5f * std::sin(t * 6.0f);
        hudChip(d, s.scale, ImVec2(s.midX(), gaugeY - s.px(38.0f)),
                "PERFECT 0.14s", UiColor::yellow, UiColor::yellow);
        EggFx::burst(d, ImVec2(s.midX(), s.midY()),
                     std::fmod(t, 1.1f) / 1.1f, s.px(20.0f), s.px(120.0f), 18,
                     EggFx::fade(UiColor::yellow, 0.35f + 0.25f * pulse),
                     s.scale, 29);
    }
}
// ---------------------------------------------------------------- gg

GgEgg::GgEgg()
    : EasterEgg(
        "HIDDEN EASTER EGG", "GG EZ?",
        "Victory dance terbuka. Jangan lupa tetap respect lawan.") {}

void GgEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    s.backdrop(IM_COL32(26, 14, 44, 255), IM_COL32(8, 5, 18, 255));

    ImDrawList* d = s.draw;
    float t = s.t();

    static const ImU32 palette[4] = {
        UiColor::pink, UiColor::green, UiColor::yellow, UiColor::soft
    };

    d->PushClipRect(ImVec2(s.origin.x, s.top()), ImVec2(s.max().x, s.bottom()), true);
    for (int i = 0; i < 56; ++i) {
        float speed = 0.08f + EggFx::hash01(i * 3) * 0.16f;
        float fy = std::fmod(EggFx::hash01(i * 7) + t * speed, 1.0f);
        float fx = EggFx::hash01(i * 11) + std::sin(t * 1.4f + static_cast<float>(i)) * 0.015f;
        float px = s.x(fx);
        float py = EggFx::lerp(s.top(), s.bottom(), fy);
        float size = s.px(3.0f + EggFx::hash01(i * 13) * 3.5f);
        float rot = t * 2.6f + static_cast<float>(i);
        float cs = std::cos(rot) * size;
        float sn = std::sin(rot) * size;
        d->AddQuadFilled(
            ImVec2(px - cs + sn, py - sn - cs),
            ImVec2(px + cs + sn, py + sn - cs),
            ImVec2(px + cs - sn, py + sn + cs),
            ImVec2(px - cs - sn, py - sn + cs),
            palette[i % 4]);
    }
    d->PopClipRect();

    float groundY = s.bottom() - s.height() * 0.02f;
    float stepW = std::min(s.width() * 0.16f, s.px(180.0f));
    float h1 = s.height() * 0.27f;
    float h2 = s.height() * 0.18f;
    float h3 = s.height() * 0.13f;

    struct Podium {
        float cx;
        float h;
        int place;
        ImU32 fill;
    };

    Podium podiums[3] = {
        { s.midX() - stepW, h2, 2, IM_COL32(62, 48, 96, 255) },
        { s.midX(), h1, 1, IM_COL32(96, 64, 142, 255) },
        { s.midX() + stepW, h3, 3, IM_COL32(52, 42, 84, 255) },
    };

    for (const Podium& p : podiums) {
        ImVec2 a(p.cx - stepW * 0.46f, groundY - p.h);
        ImVec2 b(p.cx + stepW * 0.46f, groundY);
        d->AddRectFilled(a, b, p.fill, s.px(3.0f));
        d->AddRectFilled(a, ImVec2(b.x, a.y + s.px(7.0f)),
                         EggFx::fade(UiColor::soft, 0.22f), s.px(3.0f));
        d->AddRect(a, b, IM_COL32(150, 130, 200, 140), s.px(3.0f), 0,
                   std::max(1.0f, s.scale));
        drawTextCentered(d, gFonts.bodyBold, s.px(32.0f), p.cx,
                         a.y + p.h * 0.30f, EggFx::fade(UiColor::soft, 0.55f),
                         std::to_string(p.place));
    }

    float figH = s.height() * 0.30f;
    float bounce = std::abs(std::sin(t * 3.4f)) * s.px(7.0f);

    EggFx::FigureStyle winner;
    winner.bob = std::abs(std::sin(t * 6.0f)) * 0.018f;
    winner.armLift = 0.75f + 0.25f * std::sin(t * 6.0f);
    winner.accent = IM_COL32(255, 255, 255, 190);

    EggFx::figure(d, ImVec2(s.midX(), groundY - h1 - bounce), figH,
                  IM_COL32(255, 92, 200, 255), winner);

    EggFx::figure(d, ImVec2(s.midX() - stepW, groundY - h2), figH * 0.88f,
                  IM_COL32(120, 130, 180, 255));

    EggFx::FigureStyle third;
    third.armLift = 0.4f;
    EggFx::figure(d, ImVec2(s.midX() + stepW, groundY - h3), figH * 0.82f,
                  IM_COL32(100, 110, 160, 255), third);

    // Trofi di atas juara.
    float trophyX = s.midX();
    float trophyY = groundY - h1 - figH * 1.18f - bounce;
    float cupW = s.px(30.0f);
    ImVec2 cup[4] = {
        ImVec2(trophyX - cupW * 0.5f, trophyY - cupW * 0.55f),
        ImVec2(trophyX + cupW * 0.5f, trophyY - cupW * 0.55f),
        ImVec2(trophyX + cupW * 0.26f, trophyY + cupW * 0.10f),
        ImVec2(trophyX - cupW * 0.26f, trophyY + cupW * 0.10f),
    };
    d->AddConvexPolyFilled(cup, 4, UiColor::yellow);
    d->AddRectFilled(ImVec2(trophyX - cupW * 0.08f, trophyY + cupW * 0.10f),
                     ImVec2(trophyX + cupW * 0.08f, trophyY + cupW * 0.34f),
                     UiColor::yellow);
    d->AddRectFilled(ImVec2(trophyX - cupW * 0.30f, trophyY + cupW * 0.34f),
                     ImVec2(trophyX + cupW * 0.30f, trophyY + cupW * 0.46f),
                     UiColor::yellow, s.px(2.0f));

    if (t > 0.85f) {
        float pop = EggFx::easeOutBack(clampf((t - 0.85f) / 0.35f, 0.0f, 1.0f));
        ImVec2 bubble(s.x(0.80f), s.top() + s.height() * 0.20f);
        float bw = s.px(96.0f) * pop;
        float bh = s.px(54.0f) * pop;
        if (pop > 0.05f) {
            d->AddRectFilled(ImVec2(bubble.x - bw * 0.5f, bubble.y - bh * 0.5f),
                             ImVec2(bubble.x + bw * 0.5f, bubble.y + bh * 0.5f),
                             IM_COL32(12, 10, 22, 235), s.px(9.0f));
            d->AddRect(ImVec2(bubble.x - bw * 0.5f, bubble.y - bh * 0.5f),
                       ImVec2(bubble.x + bw * 0.5f, bubble.y + bh * 0.5f),
                       UiColor::green, s.px(9.0f), 0, std::max(1.0f, 2.0f * s.scale));
            d->AddTriangleFilled(
                ImVec2(bubble.x - bw * 0.16f, bubble.y + bh * 0.46f),
                ImVec2(bubble.x - bw * 0.30f, bubble.y + bh * 0.80f),
                ImVec2(bubble.x + bw * 0.02f, bubble.y + bh * 0.48f),
                IM_COL32(12, 10, 22, 235));
            drawTextCentered(d, gFonts.bodyBold, s.px(22.0f), bubble.x,
                             bubble.y - s.px(11.0f),
                             EggFx::fade(UiColor::green, clampf(pop, 0.0f, 1.0f)), "GG!");
        }
    }
}
// ---------------------------------------------------------------- headshot

HeadshotEgg::HeadshotEgg()
    : EasterEgg(
        "HIDDEN EASTER EGG", "ONE TAP!",
        "Headshot sempurna! Akurasi +100.") {}

void HeadshotEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    s.backdrop(IM_COL32(10, 16, 32, 255), IM_COL32(3, 4, 10, 255));

    ImDrawList* d = s.draw;
    float t = s.t();
    float horizon = s.bottom() - s.height() * 0.07f;

    for (int i = 0; i < 26; ++i) {
        float fx = EggFx::hash01(i * 3);
        float fy = EggFx::hash01(i * 7) * 0.55f;
        float twinkle = 0.35f + 0.65f
            * (0.5f + 0.5f * std::sin(t * 2.0f + static_cast<float>(i)));
        d->AddCircleFilled(ImVec2(s.x(fx), s.y(fy)), s.px(1.2f),
                           EggFx::fade(IM_COL32(220, 230, 255, 255), twinkle * 0.5f));
    }

    for (int i = 0; i < 8; ++i) {
        float bx = s.x(0.02f + static_cast<float>(i) * 0.125f);
        float bw = s.width() * 0.115f;
        float bh = s.height() * (0.10f + EggFx::hash01(i * 5) * 0.20f);
        d->AddRectFilled(ImVec2(bx, horizon - bh), ImVec2(bx + bw, horizon),
                         IM_COL32(16, 20, 34, 255));

        for (int wy = 0; wy < 4; ++wy) {
            for (int wx = 0; wx < 3; ++wx) {
                if (EggFx::hash01(i * 31 + wy * 7 + wx) < 0.55f)
                    continue;
                float px = bx + bw * (0.18f + static_cast<float>(wx) * 0.28f);
                float py = horizon - bh + bh * (0.14f + static_cast<float>(wy) * 0.22f);
                d->AddRectFilled(ImVec2(px, py),
                                 ImVec2(px + s.px(5.0f), py + s.px(6.0f)),
                                 IM_COL32(240, 200, 120, 90));
            }
        }
    }

    d->AddRectFilled(ImVec2(s.origin.x, horizon), s.max(), IM_COL32(8, 10, 18, 255));
    d->AddLine(ImVec2(s.origin.x, horizon), ImVec2(s.max().x, horizon),
               IM_COL32(90, 120, 180, 80), std::max(1.0f, s.scale));

    EggFx::vignette(d, s.origin, s.max(), 0.55f);

    // Satu putaran: target masuk, dikunci, ditembak, lalu target baru datang.
    const float period = 3.1f;
    float cycle = std::fmod(t, period);
    float intro = clampf(cycle / 0.30f, 0.0f, 1.0f);
    float outro = clampf((period - cycle) / 0.30f, 0.0f, 1.0f);
    float life = std::min(intro, outro);

    float enemyH = s.height() * 0.34f;
    ImVec2 enemyFeet(s.x(0.60f), horizon);
    ImVec2 aim(enemyFeet.x, enemyFeet.y - enemyH * 0.855f);

    const float shotAt = 1.00f;
    float shotAge = cycle - shotAt;
    bool shot = shotAge >= 0.0f;
    float fall = shot
        ? EggFx::easeOutCubic(clampf((shotAge - 0.06f) / 0.45f, 0.0f, 1.0f))
        : 0.0f;

    // Jasad menembus pandangan lalu hilang, menyisakan scope kosong sebelum loop.
    float bodyAlpha = life;
    if (shot)
        bodyAlpha *= 1.0f - clampf((shotAge - 0.55f) / 0.45f, 0.0f, 1.0f);

    EggFx::glow(d, aim, enemyH * 0.55f,
                EggFx::fade(UiColor::danger, (shot ? 0.05f : 0.09f) * bodyAlpha), 4);

    EggFx::shadow(d, ImVec2(enemyFeet.x, horizon + s.px(2.0f)),
                  enemyH * 0.16f, IM_COL32(0, 0, 0, static_cast<int>(140.0f * bodyAlpha)));

    EggFx::FigureStyle style;
    style.fall = fall;
    style.accent = shot ? 0
                        : EggFx::fade(IM_COL32(255, 120, 140, 220), bodyAlpha);
    EggFx::figure(d, enemyFeet, enemyH,
                  EggFx::fade(fall > 0.0f ? IM_COL32(92, 96, 118, 255)
                                         : IM_COL32(196, 196, 220, 255), bodyAlpha), style);

    float radius = clampf(std::min(s.width() * 0.17f, s.height() * 0.34f),
                          90.0f, 300.0f);
    float settle = clampf(t / 0.65f, 0.0f, 1.0f);
    float recoil = shot ? std::exp(-shotAge * 14.0f) * s.px(16.0f) : 0.0f;
    ImVec2 scope(
        aim.x + std::sin(t * 1.6f) * s.px(20.0f) * (1.0f - settle)
            + std::sin(t * 0.9f) * s.px(2.0f),
        aim.y + std::cos(t * 1.2f) * s.px(12.0f) * (1.0f - settle)
            + std::sin(t * 1.3f) * s.px(1.5f) - recoil);

    d->AddCircle(scope, radius, IM_COL32(0, 0, 0, 200), 0, radius * 0.045f);
    d->AddCircle(scope, radius, EggFx::fade(IM_COL32(210, 225, 255, 255), 0.85f), 0,
                 std::max(1.5f, 2.5f * s.scale));
    d->AddCircle(scope, radius * 0.965f,
                 EggFx::fade(IM_COL32(120, 160, 220, 255), 0.35f), 0,
                 std::max(1.0f, s.scale));

    for (int i = 0; i < 24; ++i) {
        float angle = kTwoPi * static_cast<float>(i) / 24.0f;
        float inner = radius * (i % 3 == 0 ? 0.87f : 0.92f);
        d->AddLine(
            ImVec2(scope.x + std::cos(angle) * inner, scope.y + std::sin(angle) * inner),
            ImVec2(scope.x + std::cos(angle) * radius * 0.955f,
                   scope.y + std::sin(angle) * radius * 0.955f),
            EggFx::fade(IM_COL32(210, 225, 255, 255), 0.55f),
            std::max(1.0f, s.scale));
    }
    ImU32 reticle = EggFx::fade(IM_COL32(235, 245, 255, 255), 0.9f);
    float lineWidth = std::max(1.0f, 1.4f * s.scale);

    d->AddLine(ImVec2(scope.x - radius * 0.92f, scope.y),
               ImVec2(scope.x - radius * 0.08f, scope.y), reticle, lineWidth);
    d->AddLine(ImVec2(scope.x + radius * 0.08f, scope.y),
               ImVec2(scope.x + radius * 0.92f, scope.y), reticle, lineWidth);
    d->AddLine(ImVec2(scope.x, scope.y - radius * 0.92f),
               ImVec2(scope.x, scope.y - radius * 0.08f), reticle, lineWidth);
    d->AddLine(ImVec2(scope.x, scope.y + radius * 0.08f),
               ImVec2(scope.x, scope.y + radius * 0.92f), reticle, lineWidth);

    for (int i = 1; i <= 4; ++i) {
        float offset = radius * 0.09f * static_cast<float>(i);
        float dot = std::max(1.0f, s.px(1.8f));
        d->AddCircleFilled(ImVec2(scope.x + offset, scope.y), dot, reticle);
        d->AddCircleFilled(ImVec2(scope.x - offset, scope.y), dot, reticle);
        d->AddCircleFilled(ImVec2(scope.x, scope.y + offset), dot, reticle);
        d->AddCircleFilled(ImVec2(scope.x, scope.y - offset), dot, reticle);
    }
    d->AddCircle(scope, radius * 0.012f, reticle, 0, std::max(1.0f, s.scale));

    float lock = clampf((cycle - 0.35f) / 0.35f, 0.0f, 1.0f)
        * (1.0f - clampf((cycle - shotAt) / 0.12f, 0.0f, 1.0f));

    if (lock > 0.0f) {
        float headRadius = enemyH * 0.108f;
        float box = headRadius * (3.4f - 1.2f * lock);
        EggFx::brackets(d, ImVec2(aim.x - box, aim.y - box),
                        ImVec2(aim.x + box, aim.y + box),
                        EggFx::fade(lock > 0.98f ? UiColor::danger : UiColor::yellow,
                                    lock * life),
                        box * 0.5f, std::max(1.0f, 2.0f * s.scale));
    }

    if (shot) {
        float pop = EggFx::easeOutBack(clampf(shotAge / 0.22f, 0.0f, 1.0f));
        float size = s.px(9.0f) * (0.7f + 0.5f * pop);
        crossMark(d, aim, size, EggFx::fade(UiColor::danger, bodyAlpha),
                  std::max(1.5f, 2.5f * s.scale));
    }
    else if (life > 0.0f) {
        float pulse = 0.55f + 0.45f * std::sin(t * 6.0f);
        float marker = s.px(9.0f);
        d->AddQuad(ImVec2(aim.x, aim.y - marker * 1.7f),
                   ImVec2(aim.x + marker, aim.y),
                   ImVec2(aim.x, aim.y + marker * 1.7f),
                   ImVec2(aim.x - marker, aim.y),
                   EggFx::fade(UiColor::danger, pulse * life), 0,
                   std::max(1.0f, 1.5f * s.scale));
    }

    if (shotAge >= 0.0f && shotAge < 0.20f) {
        float k = 1.0f - shotAge / 0.20f;
        ImVec2 muzzle(s.x(0.95f), s.bottom() - s.height() * 0.10f);
        d->AddLine(muzzle, aim,
                   EggFx::fade(IM_COL32(255, 245, 200, 255), k),
                   std::max(2.0f, 3.0f * s.scale));
        d->AddCircleFilled(muzzle, s.px(10.0f) * k,
                           EggFx::fade(UiColor::yellow, k));
        d->AddCircleFilled(aim, radius * 0.10f * k,
                           EggFx::fade(IM_COL32(255, 255, 255, 255), k * 0.8f));
    }

    if (shot) {
        EggFx::burst(d, aim, shotAge / 0.55f, s.px(4.0f), radius * 0.55f, 26,
                     UiColor::danger, s.scale, 9);
        EggFx::shards(d, aim, shotAge / 0.65f, 10, radius * 0.45f, s.px(4.0f),
                      IM_COL32(255, 90, 120, 255), 3);

        float ringProgress = clampf(shotAge / 0.80f, 0.0f, 1.0f);
        if (ringProgress < 1.0f) {
            d->AddCircle(aim, radius * (0.15f + 0.90f * ringProgress),
                         EggFx::fade(UiColor::white, (1.0f - ringProgress) * 0.5f), 0,
                         std::max(1.0f, 2.0f * s.scale));
        }
    }

    if (shotAge >= 0.0f && shotAge < 0.12f) {
        float k = 1.0f - shotAge / 0.12f;
        d->AddRectFilled(s.origin, s.max(),
                         IM_COL32(255, 255, 255, static_cast<int>(k * 230.0f)));
    }

    hudChip(d, s.scale,
            ImVec2(s.left() + s.width() * 0.12f, s.top() + s.height() * 0.09f),
            shot ? "TARGET DOWN" : "TARGET ACQUIRED",
            shot ? UiColor::danger : UiColor::yellow,
            shot ? UiColor::dangerSoft : UiColor::yellow);

    // Kill feed di kanan atas: memperjelas siapa yang ditembak.
    if (shotAge > 0.10f && shotAge < 1.85f) {
        float show = clampf((shotAge - 0.10f) / 0.18f, 0.0f, 1.0f);
        float feedW = s.px(196.0f);
        float feedH = s.px(26.0f);
        ImVec2 fa(s.right() - feedW, s.top() + s.height() * 0.065f);
        ImVec2 fb(fa.x + feedW, fa.y + feedH);

        d->AddRectFilled(fa, fb, IM_COL32(8, 10, 18, static_cast<int>(210 * show)),
                         s.px(3.0f));
        d->AddRect(fa, fb, EggFx::fade(IM_COL32(220, 90, 120, 255), show),
                   s.px(3.0f), 0, std::max(1.0f, s.scale));

        float ty = fa.y + (feedH - calcText(gFonts.mono, s.px(11.0f), "Ag").y) * 0.5f;
        drawText(d, gFonts.mono, s.px(11.0f),
                 ImVec2(fa.x + s.px(8.0f), ty),
                 EggFx::fade(UiColor::soft, show), "you");
        drawText(d, gFonts.mono, s.px(11.0f),
                 ImVec2(fa.x + s.px(34.0f), ty),
                 EggFx::fade(UiColor::muted, show), ">");
        drawText(d, gFonts.mono, s.px(11.0f),
                 ImVec2(fa.x + s.px(46.0f), ty),
                 EggFx::fade(UiColor::dangerSoft, show), "enemy_01");

        ImVec2 hsPos(fb.x - s.px(30.0f), ty - s.px(1.0f));
        d->AddRectFilled(ImVec2(hsPos.x - s.px(3.0f), hsPos.y - s.px(1.0f)),
                         ImVec2(hsPos.x + s.px(27.0f), hsPos.y + s.px(15.0f)),
                         EggFx::fade(UiColor::yellow, show * 0.90f), s.px(2.0f));
        drawText(d, gFonts.mono, s.px(10.0f), hsPos,
                 EggFx::fade(IM_COL32(20, 16, 4, 255), show), "HS");
    }

    drawText(d, gFonts.mono, s.px(11.0f),
             ImVec2(s.left(), s.bottom() - s.height() * 0.055f),
             UiColor::muted, "RANGE 42m   WIND 0.2");

    std::string ammo = shot ? "AMMO 0 / 1" : "AMMO 1 / 1";
    ImVec2 ammoSize = calcText(gFonts.mono, s.px(11.0f), ammo);
    drawText(d, gFonts.mono, s.px(11.0f),
             ImVec2(s.right() - ammoSize.x, s.bottom() - s.height() * 0.055f),
             shot ? UiColor::danger : UiColor::soft, ammo);

    drawText(d, gFonts.mono, s.px(11.0f),
             ImVec2(scope.x + radius * 0.70f, scope.y + radius * 0.42f),
             EggFx::fade(UiColor::muted, 0.7f), "4.0x");

    if (shot && bodyAlpha > 0.01f) {
        float pop = EggFx::easeOutBack(clampf((shotAge - 0.06f) / 0.30f, 0.0f, 1.0f));
        float size = s.px(22.0f) * (0.85f + 0.15f * pop);
        drawTextCentered(d, gFonts.bodyBold, size, s.x(0.24f),
                         s.top() + s.height() * 0.50f,
                         EggFx::fade(UiColor::danger,
                                     clampf(pop, 0.0f, 1.0f) * bodyAlpha),
                         "HEADSHOT  +100");
    }
}
// ---------------------------------------------------------------- boss

BossEgg::BossEgg()
    : EasterEgg(
        "HIDDEN EASTER EGG", "BOSS FIGHT",
        "Boss muncul! Siapkan strategi dan panggil party-mu.") {}

ImU32 BossEgg::accent() const { return UiColor::danger; }
ImU32 BossEgg::titleColor() const { return UiColor::danger; }

void BossEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    s.backdrop(IM_COL32(26, 8, 16, 255), IM_COL32(7, 3, 6, 255));

    ImDrawList* d = s.draw;
    float t = s.t();
    float floorY = s.bottom() - s.height() * 0.03f;

    for (int i = 0; i < 3; ++i) {
        float phase = std::fmod(t * 0.7f + static_cast<float>(i) / 3.0f, 1.0f);
        ImVec2 c(s.x(0.22f + static_cast<float>(i) * 0.28f), floorY);
        float r = s.height() * (0.05f + phase * 0.09f);
        d->AddEllipseFilled(c, ImVec2(r, r * 0.30f),
                            EggFx::fade(UiColor::danger, (1.0f - phase) * 0.20f),
                            0.0f, 32);
        d->AddEllipse(c, ImVec2(r, r * 0.30f),
                      EggFx::fade(UiColor::danger, (1.0f - phase) * 0.55f),
                      0.0f, 32, std::max(1.0f, 1.5f * s.scale));
    }

    float enter = EggFx::easeOutCubic(clampf(t / 0.55f, 0.0f, 1.0f));
    float rise = (1.0f - enter) * s.height() * 0.35f;

    float bossH = s.height() * 0.72f;
    float topY = floorY - bossH + rise;
    float headW = s.height() * 0.34f;
    float headH = headW * 0.95f;
    float headTop = topY + bossH * 0.03f;
    float shoulderY = topY + bossH * 0.26f;
    float hemY = floorY + rise;
    ImVec2 headCenter(s.midX(), headTop + headH * 0.48f);
    float shoulderHalf = headW * 1.05f;
    float hemHalf = std::min(headW * 1.95f, s.width() * 0.26f);

    // Aura gelap di belakang boss supaya siluetnya terpisah dari latar.
    EggFx::glow(d, ImVec2(s.midX(), topY + bossH * 0.50f), bossH * 0.55f,
                EggFx::fade(UiColor::danger, 0.10f), 4);

    // Jubah: trapesium dengan panel tengah lebih terang supaya volumenya terbaca.
    ImVec2 cloak[4] = {
        ImVec2(s.midX() - hemHalf, hemY),
        ImVec2(s.midX() + hemHalf, hemY),
        ImVec2(s.midX() + shoulderHalf, shoulderY),
        ImVec2(s.midX() - shoulderHalf, shoulderY),
    };
    d->AddConvexPolyFilled(cloak, 4, IM_COL32(46, 15, 26, 255));

    ImVec2 panel[4] = {
        ImVec2(s.midX() - hemHalf * 0.34f, hemY),
        ImVec2(s.midX() + hemHalf * 0.34f, hemY),
        ImVec2(s.midX() + shoulderHalf * 0.56f, shoulderY + bossH * 0.03f),
        ImVec2(s.midX() - shoulderHalf * 0.56f, shoulderY + bossH * 0.03f),
    };
    d->AddConvexPolyFilled(panel, 4, IM_COL32(62, 20, 34, 255));

    // Tepi bawah jubah dibuat bergerigi dengan takik warna latar.
    ImU32 notchCol = IM_COL32(11, 5, 9, 255);
    for (int i = 0; i < 9; ++i) {
        float x0 = s.midX() - hemHalf + hemHalf * 2.0f * static_cast<float>(i) / 9.0f;
        float x1 = s.midX() - hemHalf + hemHalf * 2.0f * static_cast<float>(i + 1) / 9.0f;
        float dip = bossH * (i % 2 == 0 ? 0.05f : 0.025f);
        d->AddTriangleFilled(ImVec2(x0, hemY), ImVec2(x1, hemY),
                             ImVec2((x0 + x1) * 0.5f, hemY - dip), notchCol);
    }

    // Pundak berpelat + inti energi di dada.
    for (int side = -1; side <= 1; side += 2) {
        ImVec2 pauldron(s.midX() + static_cast<float>(side) * shoulderHalf,
                        shoulderY + bossH * 0.02f);
        d->AddCircleFilled(pauldron, headW * 0.21f, IM_COL32(78, 24, 40, 255), 24);
        d->AddCircle(pauldron, headW * 0.21f, EggFx::fade(UiColor::danger, 0.35f),
                     24, std::max(1.0f, 1.5f * s.scale));
    }

    float corePulse = 0.6f + 0.4f * std::sin(t * 3.0f);
    ImVec2 core(s.midX(), shoulderY + bossH * 0.26f);
    d->AddCircleFilled(core, headW * 0.19f, IM_COL32(90, 22, 40, 255), 24);
    d->AddCircleFilled(core, headW * 0.10f,
                       EggFx::fade(UiColor::danger, 0.65f + 0.35f * corePulse), 0);
    d->AddLine(ImVec2(s.midX() - hemHalf * 0.30f, shoulderY + bossH * 0.52f),
               ImVec2(s.midX() + hemHalf * 0.30f, shoulderY + bossH * 0.52f),
               EggFx::fade(UiColor::danger, 0.22f), std::max(1.5f, 2.0f * s.scale));

    // Lengan terangkat dengan cakar, keluar dari siluet jubah.
    for (int side = -1; side <= 1; side += 2) {
        ImVec2 shoulder(s.midX() + static_cast<float>(side) * shoulderHalf,
                        shoulderY + bossH * 0.05f);
        ImVec2 elbow(s.midX() + static_cast<float>(side) * (shoulderHalf + headW * 0.60f),
                     shoulderY - bossH * 0.02f);
        ImVec2 hand(s.midX() + static_cast<float>(side) * (shoulderHalf + headW * 0.48f),
                    shoulderY - bossH * 0.22f);

        d->AddLine(shoulder, elbow, IM_COL32(86, 30, 48, 255),
                   std::max(4.0f, s.px(21.0f)));
        d->AddLine(elbow, hand, IM_COL32(86, 30, 48, 255),
                   std::max(3.0f, s.px(16.0f)));
        d->AddCircleFilled(hand, headW * 0.15f, IM_COL32(104, 34, 54, 255), 20);

        for (int c = 0; c < 3; ++c) {
            float spread = (static_cast<float>(c) - 1.0f) * s.px(11.0f);
            d->AddLine(hand, ImVec2(hand.x + static_cast<float>(side) * s.px(14.0f),
                                    hand.y - s.px(22.0f) + spread),
                       IM_COL32(200, 180, 190, 235),
                       std::max(1.5f, 2.5f * s.scale));
        }
    }

    // Tanduk melengkung keluar dari kepala.
    for (int side = -1; side <= 1; side += 2) {
        float sx = headCenter.x + static_cast<float>(side) * headW * 0.42f;
        float sy = headTop + headH * 0.20f;
        ImVec2 horn[3] = {
            ImVec2(sx, sy),
            ImVec2(sx + static_cast<float>(side) * headW * 0.40f, sy - headH * 0.24f),
            ImVec2(sx + static_cast<float>(side) * headW * 0.20f, sy + headH * 0.14f),
        };
        d->AddConvexPolyFilled(horn, 3, IM_COL32(150, 54, 70, 255));
    }

    // Kepala + helm.
    ImVec2 headA(headCenter.x - headW * 0.5f, headTop);
    ImVec2 headB(headCenter.x + headW * 0.5f, headTop + headH);
    d->AddRectFilled(headA, headB, IM_COL32(74, 26, 42, 255), headW * 0.20f);
    d->AddRectFilled(ImVec2(headA.x, headA.y),
                     ImVec2(headB.x, headA.y + headH * 0.16f),
                     IM_COL32(52, 16, 28, 255), headW * 0.20f);
    d->AddLine(ImVec2(headA.x + headW * 0.06f, headA.y + headH * 0.16f),
               ImVec2(headB.x - headW * 0.06f, headA.y + headH * 0.16f),
               EggFx::fade(UiColor::danger, 0.45f), std::max(1.5f, 2.0f * s.scale));

    float pulse = 0.65f + 0.35f * std::sin(t * 3.2f);
    for (int side = -1; side <= 1; side += 2) {
        ImVec2 eye(headCenter.x + static_cast<float>(side) * headW * 0.22f,
                   headTop + headH * 0.40f);
        EggFx::glow(d, eye, headW * 0.20f,
                    EggFx::fade(UiColor::danger, 0.22f * pulse), 4);

        ImVec2 eyeShape[4] = {
            ImVec2(eye.x - static_cast<float>(side) * headW * 0.11f, eye.y - headH * 0.05f),
            ImVec2(eye.x + static_cast<float>(side) * headW * 0.11f, eye.y + headH * 0.02f),
            ImVec2(eye.x + static_cast<float>(side) * headW * 0.10f, eye.y + headH * 0.045f),
            ImVec2(eye.x - static_cast<float>(side) * headW * 0.10f, eye.y - headH * 0.025f),
        };
        d->AddConvexPolyFilled(eyeShape, 4,
                               EggFx::fade(IM_COL32(255, 92, 92, 255),
                                           0.75f + 0.25f * pulse));

        d->AddLine(ImVec2(eye.x - static_cast<float>(side) * headW * 0.12f,
                          eye.y - headH * 0.10f),
                   ImVec2(eye.x + static_cast<float>(side) * headW * 0.12f,
                          eye.y - headH * 0.05f),
                   IM_COL32(40, 10, 18, 255), std::max(2.0f, 3.0f * s.scale));
    }

    ImVec2 mouth(s.midX(), headTop + headH * 0.78f);
    d->AddRectFilled(
        ImVec2(mouth.x - headW * 0.24f, mouth.y - headH * 0.07f),
        ImVec2(mouth.x + headW * 0.24f, mouth.y + headH * 0.07f),
        IM_COL32(10, 4, 8, 255), headH * 0.05f);

    for (int i = 0; i < 5; ++i) {
        float fx = mouth.x - headW * 0.19f + static_cast<float>(i) * headW * 0.086f;
        d->AddTriangleFilled(
            ImVec2(fx, mouth.y - headH * 0.07f),
            ImVec2(fx + headW * 0.040f, mouth.y - headH * 0.07f),
            ImVec2(fx + headW * 0.020f, mouth.y - headH * 0.020f),
            IM_COL32(230, 214, 220, 220));
        d->AddTriangleFilled(
            ImVec2(fx + headW * 0.020f, mouth.y + headH * 0.07f),
            ImVec2(fx + headW * 0.060f, mouth.y + headH * 0.07f),
            ImVec2(fx + headW * 0.040f, mouth.y + headH * 0.024f),
            IM_COL32(230, 214, 220, 200));
    }

    float hpTarget = 1.0f - 0.62f * EggFx::easeOutCubic(
        clampf((t - 0.55f) / 1.7f, 0.0f, 1.0f));
    float hp = std::floor(hpTarget * 24.0f) / 24.0f;

    float barW = s.width() * 0.72f;
    float barX = s.midX() - barW * 0.5f;
    float barY = s.top() + s.px(19.0f);
    float barH = s.px(12.0f);

    drawText(d, gFonts.mono, s.px(12.0f),
             ImVec2(barX, s.top() + s.px(1.0f)),
             UiColor::dangerSoft, "BOSS  //  ANCIENT WARDEN");

    for (int i = 0; i < 24; ++i) {
        float segmentW = barW / 24.0f - s.px(2.0f);
        float x = barX + barW / 24.0f * static_cast<float>(i);
        bool on = (static_cast<float>(i) + 1.0f) / 24.0f <= hp + 0.001f;
        d->AddRectFilled(ImVec2(x, barY), ImVec2(x + segmentW, barY + barH),
                         on ? UiColor::danger : IM_COL32(50, 24, 32, 255));
    }

    char percent[16];
    std::snprintf(percent, sizeof(percent), "%d%%",
                  static_cast<int>(hp * 100.0f));
    ImVec2 percentSize = calcText(gFonts.mono, s.px(12.0f), percent);
    drawText(d, gFonts.mono, s.px(12.0f),
             ImVec2(barX + barW - percentSize.x, s.top() + s.px(1.0f)),
             UiColor::dangerSoft, percent);

    for (int i = 0; i < 4; ++i) {
        float at = 0.75f + static_cast<float>(i) * 0.45f;
        float age = t - at;
        if (age < 0.0f)
            continue;

        if (age < 0.32f) {
            float p = age / 0.32f;
            float baseAngle = -2.2f + static_cast<float>(i) * 0.7f;
            d->PathArcTo(ImVec2(s.midX(), headTop + headH * 0.55f),
                         headW * (0.55f + 0.35f * p),
                         baseAngle + p * 1.8f, baseAngle + p * 1.8f + 0.9f, 16);
            d->PathStroke(EggFx::fade(UiColor::white, 1.0f - p),
                          std::max(2.0f, 4.0f * s.scale));
        }

        if (age < 0.70f) {
            float riseText = age / 0.70f;
            bool critical = i == 3;
            std::string damage = critical ? "CRIT 512"
                                          : std::to_string(128 + i * 96);
            drawTextCentered(d, gFonts.bodyBold, s.px(20.0f) * (1.0f + 0.3f * riseText),
                             s.midX() + (i % 2 == 0 ? -1.0f : 1.0f) * s.px(70.0f),
                             headTop + headH * 0.55f - riseText * s.px(80.0f),
                             EggFx::fade(critical ? UiColor::yellow : UiColor::white,
                                         1.0f - riseText), damage);
        }
    }

    if (t > 2.20f) {
        hudChip(d, s.scale, ImVec2(s.midX(), barY + barH + s.px(30.0f)),
                "PHASE 2  //  ENRAGED", UiColor::yellow, UiColor::yellow);
    }
}
// ---------------------------------------------------------------- konami

KonamiEgg::KonamiEgg()
    : EasterEgg(
        "HIDDEN EASTER EGG", "CHEAT CODE?",
        "Kode rahasia ditemukan. Kamu benar-benar gamer sejati.") {}

void KonamiEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    s.backdrop(IM_COL32(18, 12, 38, 255), IM_COL32(6, 4, 16, 255));

    ImDrawList* d = s.draw;
    float t = s.t();

    static const char* keys[10] = {
        u8"↑", u8"↑", u8"↓", u8"↓", u8"←",
        u8"→", u8"←", u8"→", "B", "A"
    };

    const float start = 0.25f;
    const float step = 0.165f;
    float capW = std::min(s.width() * 0.072f, s.px(76.0f));
    float capH = capW * 1.02f;
    float gap = capW * 0.16f;
    float totalW = capW * 10.0f + gap * 9.0f;
    float startX = s.midX() - totalW * 0.5f + capW * 0.5f;
    float centerY = s.midY() - s.height() * 0.02f;
    int lit = 0;

    for (int i = 0; i < 10; ++i) {
        float at = start + static_cast<float>(i) * step;
        bool active = t >= at;
        float press = active ? clampf(1.0f - (t - at) / 0.30f, 0.0f, 1.0f) : 0.0f;
        if (active)
            ++lit;

        ImVec2 center(startX + static_cast<float>(i) * (capW + gap), centerY);
        ImU32 face = active ? IM_COL32(58, 34, 92, 255) : IM_COL32(28, 22, 52, 255);
        ImU32 edge = active ? UiColor::pink : IM_COL32(70, 60, 110, 255);
        ImU32 glyph = active ? UiColor::yellow : UiColor::muted;

        if (active) {
            float glowK = clampf(1.0f - (t - at) / 0.5f, 0.0f, 1.0f);
            EggFx::glow(d, center, capW * 0.85f,
                        EggFx::fade(UiColor::pink, 0.18f * glowK), 3);
        }

        EggFx::keycap(d, center, capW, capH, press, face, edge, keys[i],
                      gFonts.bodyBold, capW * 0.52f, glyph);
    }

    float barY = centerY + capH * 1.05f;
    float barW = totalW * 0.8f;
    barTrack(d, ImVec2(s.midX() - barW * 0.5f, barY),
             ImVec2(s.midX() + barW * 0.5f, barY + s.px(5.0f)),
             static_cast<float>(lit) / 10.0f, IM_COL32(30, 24, 56, 255),
             UiColor::pink, s.px(3.0f));

    drawTextCentered(d, gFonts.mono, s.px(11.0f), s.midX(), barY + s.px(12.0f),
                     UiColor::muted, std::to_string(lit) + " / 10 INPUT");

    if (lit >= 10) {
        float age = t - (start + 10.0f * step);
        if (age >= 0.0f) {
            float pop = EggFx::easeOutBack(clampf(age / 0.45f, 0.0f, 1.0f));
            float size = s.px(40.0f) * (0.6f + 0.4f * pop);
            drawTextCentered(d, gFonts.bodyBold, size, s.midX(), barY + capH * 1.05f,
                             EggFx::fade(UiColor::yellow, clampf(pop, 0.0f, 1.0f)),
                             "30 LIVES");

            for (int i = 0; i < 3; ++i) {
                EggFx::burst(d, ImVec2(s.x(0.30f + 0.20f * static_cast<float>(i)), centerY),
                             age / 0.8f, s.px(8.0f), s.px(120.0f), 18,
                             UiColor::yellow, s.scale, i * 21);
            }

            if (age < 0.15f)
                d->AddRectFilled(s.origin, s.max(),
                                 IM_COL32(255, 255, 255,
                                          static_cast<int>((1.0f - age / 0.15f) * 140.0f)));
        }
    }
}
// ---------------------------------------------------------------- ultimate

UltimateEgg::UltimateEgg()
    : EasterEgg(
        "POWER UP", "ULTIMATE READY!",
        "Energi penuh! Saatnya membalikkan keadaan.") {}

void UltimateEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    s.backdrop(IM_COL32(30, 18, 4, 255), IM_COL32(9, 6, 2, 255));

    ImDrawList* d = s.draw;
    float t = s.t();
    float charge = clampf(t / 1.5f, 0.0f, 1.0f);
    float groundY = s.bottom() - s.height() * 0.04f;
    ImVec2 base(s.midX(), groundY);
    float figH = s.height() * 0.56f;

    for (int i = 0; i < 3; ++i) {
        float phase = std::fmod(t * 0.8f + static_cast<float>(i) / 3.0f, 1.0f);
        float r = s.width() * (0.06f + phase * 0.22f);
        d->AddEllipse(base, ImVec2(r, r * 0.28f),
                      EggFx::fade(UiColor::yellow, (1.0f - phase) * 0.35f),
                      0.0f, 40, std::max(1.0f, 1.5f * s.scale));
    }

    for (int i = 0; i < 4; ++i) {
        float phase = std::fmod(t * 0.55f + static_cast<float>(i) / 4.0f, 1.0f);
        float ry = base.y - phase * s.height() * 0.70f;
        float r = s.width() * 0.14f * (1.0f - phase * 0.6f);
        d->AddEllipse(ImVec2(base.x, ry), ImVec2(r, r * 0.30f),
                      EggFx::fade(UiColor::yellow, (1.0f - phase) * 0.30f),
                      0.0f, 36, std::max(1.0f, s.scale));
    }

    for (int i = 0; i < 24; ++i) {
        float angle = kTwoPi * static_cast<float>(i) / 24.0f + t * 2.2f;
        float radius = s.width() * (0.26f - 0.16f * charge)
            * (0.60f + 0.40f * EggFx::hash01(i * 5));
        float h = s.height() * 0.30f;
        ImVec2 p(base.x + std::cos(angle) * radius,
                 base.y - h * 0.55f + std::sin(angle) * h * 0.35f);
        d->AddCircleFilled(p, s.px(2.2f + 1.8f * charge),
                           EggFx::fade(UiColor::yellow, 0.25f + 0.55f * charge));
    }

    EggFx::glow(d, ImVec2(base.x, base.y - figH * 0.45f), figH * 0.55f,
                EggFx::fade(UiColor::yellow, 0.10f + 0.22f * charge), 5);

    EggFx::shadow(d, ImVec2(base.x, groundY + s.px(2.0f)), figH * 0.16f,
                  IM_COL32(0, 0, 0, 130));

    EggFx::FigureStyle style;
    style.accent = IM_COL32(255, 230, 109, 220);
    style.bob = std::sin(t * 4.0f) * 0.008f;
    EggFx::figure(d, base, figH, IM_COL32(226, 170, 88, 255), style);

    if (charge > 0.65f) {
        float spike = (charge - 0.65f) / 0.35f;
        float pulse = 0.6f + 0.4f * std::sin(t * 10.0f);
        for (int i = 0; i < 10; ++i) {
            float angle = kTwoPi * static_cast<float>(i) / 10.0f + t * 0.6f;
            float inner = figH * 0.30f;
            float outer = figH * (0.30f + 0.22f * spike * pulse);
            ImVec2 c(base.x, base.y - figH * 0.55f);
            d->AddTriangleFilled(
                ImVec2(c.x + std::cos(angle - 0.05f) * inner,
                       c.y + std::sin(angle - 0.05f) * inner),
                ImVec2(c.x + std::cos(angle) * outer,
                       c.y + std::sin(angle) * outer),
                ImVec2(c.x + std::cos(angle + 0.05f) * inner,
                       c.y + std::sin(angle + 0.05f) * inner),
                EggFx::fade(UiColor::yellow, 0.35f * spike));
        }
    }

    float barW = s.width() * 0.56f;
    float barX = s.midX() - barW * 0.5f;
    float barY = s.top() + s.height() * 0.06f;
    float barH = s.px(14.0f);

    drawText(d, gFonts.mono, s.px(12.0f), ImVec2(barX, barY - s.px(17.0f)),
             UiColor::muted, "ULTIMATE CHARGE");

    d->AddRectFilled(ImVec2(barX, barY), ImVec2(barX + barW, barY + barH),
                     IM_COL32(52, 38, 12, 255), s.px(3.0f));
    d->AddRectFilled(ImVec2(barX + s.px(2.0f), barY + s.px(2.0f)),
                     ImVec2(barX + s.px(2.0f) + (barW - s.px(4.0f)) * charge,
                            barY + barH - s.px(2.0f)),
                     charge >= 1.0f ? UiColor::yellow : IM_COL32(255, 196, 92, 255),
                     s.px(2.0f));

    for (int i = 1; i < 10; ++i) {
        float gx = barX + barW * static_cast<float>(i) / 10.0f;
        d->AddLine(ImVec2(gx, barY), ImVec2(gx, barY + barH),
                   IM_COL32(20, 14, 4, 160), 1.0f);
    }

    char percent[16];
    std::snprintf(percent, sizeof(percent), "%d%%", static_cast<int>(charge * 100.0f));
    ImVec2 percentSize = calcText(gFonts.mono, s.px(12.0f), percent);
    drawText(d, gFonts.mono, s.px(12.0f),
             ImVec2(barX + barW - percentSize.x, barY + barH + s.px(4.0f)),
             UiColor::yellow, percent);

    float age = t - 1.5f;
    if (age >= 0.0f) {
        float p = clampf(age / 0.85f, 0.0f, 1.0f);
        if (p < 1.0f) {
            d->AddEllipse(ImVec2(base.x, base.y - figH * 0.40f),
                          ImVec2(s.width() * 0.5f * p, s.height() * 0.30f * p),
                          EggFx::fade(UiColor::yellow, (1.0f - p) * 0.8f),
                          0.0f, 48, std::max(1.0f, 3.0f * s.scale));
            d->AddRectFilled(ImVec2(s.origin.x, base.y - figH * 0.42f - s.px(2.0f)),
                             ImVec2(s.max().x, base.y - figH * 0.42f + s.px(2.0f)),
                             EggFx::fade(IM_COL32(255, 255, 255, 255), (1.0f - p) * 0.5f));
        }

        EggFx::burst(d, ImVec2(base.x, base.y - figH * 0.45f), age / 0.70f,
                     s.px(10.0f), s.width() * 0.40f, 30, UiColor::yellow,
                     s.scale, 5);

        if (age < 0.15f)
            d->AddRectFilled(s.origin, s.max(),
                             IM_COL32(255, 250, 220,
                                      static_cast<int>((1.0f - age / 0.15f) * 180.0f)));

        for (int i = 0; i < 3; ++i) {
            if (std::fmod(age + static_cast<float>(i) * 0.11f, 0.30f) > 0.09f)
                continue;

            float startY = barY + barH + s.px(46.0f);
            ImVec2 point(s.midX() + (EggFx::hash01(i * 3 + 1) - 0.5f) * s.width() * 0.5f,
                         startY);
            ImVec2 target(base.x, base.y - figH * 0.60f);
            for (int seg = 1; seg <= 6; ++seg) {
                float f = static_cast<float>(seg) / 6.0f;
                ImVec2 next(
                    EggFx::lerp(point.x, target.x, f)
                        + (EggFx::hash01(i * 31 + seg * 7) - 0.5f) * s.px(40.0f) * f,
                    EggFx::lerp(startY, target.y, f));
                d->AddLine(point, next, EggFx::fade(UiColor::white, 0.8f),
                           std::max(1.0f, 2.0f * s.scale));
                point = next;
            }
        }
    }
}
// ---------------------------------------------------------------- glitch

GlitchEgg::GlitchEgg()
    : EasterEgg(
        "SIGNAL LOST", "GLITCH!",
        "Realitas game sempat tersendat. Sinkronisasi ulang...") {}

ImU32 GlitchEgg::titleColor() const { return UiColor::white; }
bool GlitchEgg::glitchStyle() const { return true; }

void GlitchEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    s.backdrop(IM_COL32(10, 8, 18, 255), IM_COL32(3, 3, 9, 255));

    ImDrawList* d = s.draw;
    double elapsed = ctx.elapsed;
    int phase = stepIndex(elapsed, 0.09, 4);

    static const float shifts[4] = { 0.0f, 0.014f, -0.018f, 0.008f };
    float panelW = std::min(s.width() * 0.64f, s.px(780.0f));
    float panelH = s.height() * 0.68f;
    float jitter = (phase % 2 == 0 ? -1.0f : 1.0f) * s.px(2.0f);
    ImVec2 a(s.midX() - panelW * 0.5f + jitter, s.midY() - panelH * 0.5f);
    ImVec2 b(a.x + panelW, a.y + panelH);

    d->AddRectFilled(ImVec2(a.x + s.px(7.0f), a.y + s.px(9.0f)),
                     ImVec2(b.x + s.px(7.0f), b.y + s.px(9.0f)),
                     IM_COL32(0, 0, 0, 130), s.px(9.0f));
    d->AddRectFilled(a, b, IM_COL32(8, 10, 20, 255), s.px(9.0f));
    d->AddRect(a, b, EggFx::fade(kGlitchBlue, 0.70f), s.px(9.0f), 0,
               std::max(1.5f, 2.0f * s.scale));

    d->PushClipRect(a, b, true);

    for (float sy = a.y; sy < b.y; sy += s.px(4.0f))
        d->AddLine(ImVec2(a.x, sy), ImVec2(b.x, sy), IM_COL32(255, 255, 255, 16), 1.0f);

    int blockPhase = stepIndex(elapsed, 0.12, 6);
    for (int i = 0; i < 6; ++i) {
        float by = a.y + EggFx::hash01(i * 3 + blockPhase * 17) * panelH;
        float bh = panelH * (0.012f + EggFx::hash01(i * 7) * 0.045f);
        float bx = a.x + EggFx::hash01(i * 11 + blockPhase) * panelW * 0.7f;
        float bw = panelW * (0.08f + EggFx::hash01(i * 13) * 0.28f);
        d->AddRectFilled(ImVec2(bx, by), ImVec2(bx + bw, by + bh),
                         IM_COL32(255, 255, 255, 16));
    }

    const char* word = "GL1TCH";
    float textSize = clampf(panelW * 0.17f, 34.0f, 96.0f);
    ImVec2 wordSize = calcText(gFonts.mono, textSize, word);
    float wordX = (a.x + b.x) * 0.5f - wordSize.x * 0.5f;
    float wordY = a.y + panelH * 0.30f - wordSize.y * 0.5f;
    float slide = shifts[phase % 4] * panelW;
    float bandH = wordSize.y / 8.0f;

    for (int i = 0; i < 8; ++i) {
        float bandTop = wordY + bandH * static_cast<float>(i);
        d->PushClipRect(ImVec2(a.x, bandTop), ImVec2(b.x, bandTop + bandH), true);

        float extra = (i % 3 == 0 ? s.px(4.0f) : 0.0f);
        float x = wordX + slide + extra;

        drawText(d, gFonts.mono, textSize, ImVec2(x - s.px(5.0f), wordY),
                 kGlitchRed, word);
        drawText(d, gFonts.mono, textSize, ImVec2(x + s.px(5.0f), wordY),
                 kGlitchBlue, word);
        drawText(d, gFonts.mono, textSize, ImVec2(x, wordY), UiColor::white, word);

        d->PopClipRect();
    }

    // Label status di dalam panel.
    float labelSize = s.px(11.0f);
    drawText(d, gFonts.mono, labelSize, ImVec2(a.x + s.px(14.0f), a.y + s.px(12.0f)),
             EggFx::fade(UiColor::danger, 0.75f + 0.25f * std::sin(s.t() * 6.0f)),
             "REC  //  NO SIGNAL");
    drawText(d, gFonts.mono, labelSize,
             ImVec2(b.x - s.px(14.0f) - calcText(gFonts.mono, labelSize, "ERR 0X7F").x,
                    a.y + s.px(12.0f)),
             EggFx::fade(UiColor::muted, 0.9f), "ERR 0X7F");

    char hexLine[64];
    std::snprintf(hexLine, sizeof(hexLine), "0x%02X%02X %02X%02X %02X%02X  NULL",
                  (phase * 37 + 11) & 0xFF, (phase * 53 + 7) & 0xFF,
                  (phase * 19 + 29) & 0xFF, (phase * 71 + 3) & 0xFF,
                  (phase * 23 + 41) & 0xFF, (phase * 61 + 13) & 0xFF);
    drawTextCentered(d, gFonts.mono, s.px(12.0f), (a.x + b.x) * 0.5f,
                     a.y + panelH * 0.66f, EggFx::fade(UiColor::green, 0.55f), hexLine);

    float barW = panelW * 0.72f;
    float barY = a.y + panelH * 0.80f;
    for (int i = 0; i < 16; ++i) {
        float segW = barW / 16.0f - s.px(2.0f);
        float x = (a.x + b.x) * 0.5f - barW * 0.5f + barW / 16.0f * static_cast<float>(i);
        bool on = EggFx::hash01(i * 7 + phase * 13) > 0.42f;
        d->AddRectFilled(ImVec2(x, barY), ImVec2(x + segW, barY + s.px(6.0f)),
                         on ? EggFx::fade(kGlitchBlue, 0.8f)
                            : IM_COL32(40, 40, 56, 255), s.px(1.0f));
    }

    d->PopClipRect();

    for (int i = 0; i < 4; ++i) {
        float side = (i % 2 == 0) ? -1.0f : 1.0f;
        float fx = (a.x + b.x) * 0.5f
            + side * (panelW * 0.5f + s.px(20.0f) + EggFx::hash01(i * 5) * s.px(40.0f));
        float fy = a.y + panelH * (0.15f + static_cast<float>(i % 3) * 0.30f)
            + EggFx::hash01(i * 11 + phase) * s.px(10.0f);
        float fw = s.px(46.0f + EggFx::hash01(i * 13) * 30.0f);
        float fh = s.px(5.0f);

        if (fx - fw * 0.5f < s.left() || fx + fw * 0.5f > s.right())
            continue;

        d->AddRectFilled(ImVec2(fx - fw * 0.5f, fy), ImVec2(fx + fw * 0.5f, fy + fh),
                         EggFx::fade(i % 2 == 0 ? kGlitchRed : kGlitchBlue, 0.35f));
    }
}

LootBoxEgg::LootBoxEgg()
    : EasterEgg(
        "MYSTERY DROP", "LOOT BOX",
        "Peti terbuka! Hasil undianmu:") {}

void LootBoxEgg::onTrigger(double now) {
    EasterEgg::onTrigger(now);
    roll = (std::rand() % 100 < 8) ? 0 : 1;
}

void LootBoxEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    bool legendary = roll != 0;

    s.backdrop(legendary ? IM_COL32(30, 22, 6, 255) : IM_COL32(18, 18, 24, 255),
               IM_COL32(8, 6, 3, 255));

    ImDrawList* d = s.draw;
    float t = s.t();

    float groundY = s.bottom() - s.height() * 0.06f;
    float chestW = std::min(s.width() * 0.19f, s.px(200.0f));
    float chestH = chestW * 0.68f;
    float chestX = s.midX();
    float chestY = groundY - chestH;
    float open = clampf((t - 0.85f) / 0.5f, 0.0f, 1.0f);
    float shake = t < 0.85f ? std::sin(t * 64.0f) * s.px(4.0f) : 0.0f;

    ImU32 aura = legendary ? UiColor::yellow : IM_COL32(150, 150, 170, 255);

    EggFx::glow(d, ImVec2(chestX, chestY + chestH * 0.4f),
                chestW * (1.1f + 0.15f * open),
                EggFx::fade(aura, 0.10f + 0.14f * open), 4);

    if (legendary && open > 0.0f) {
        for (int i = 0; i < 14; ++i) {
            float angle = kTwoPi * static_cast<float>(i) / 14.0f + t * 0.35f;
            float len = chestW * (1.0f + 0.4f * std::sin(t * 2.0f + static_cast<float>(i)));
            d->AddTriangleFilled(
                ImVec2(chestX + std::cos(angle - 0.06f) * chestW * 0.25f,
                       chestY + chestH * 0.25f + std::sin(angle - 0.06f) * chestW * 0.25f),
                ImVec2(chestX + std::cos(angle - 0.06f) * len,
                       chestY + chestH * 0.25f + std::sin(angle - 0.06f) * len),
                ImVec2(chestX + std::cos(angle + 0.06f) * len,
                       chestY + chestH * 0.25f + std::sin(angle + 0.06f) * len),
                EggFx::fade(UiColor::yellow, 0.10f * open));
        }
    }

    if (open > 0.0f) {
        float beamW = chestW * 0.34f * open;
        d->AddRectFilledMultiColor(
            ImVec2(chestX - beamW, s.top() + s.height() * 0.05f),
            ImVec2(chestX + beamW, chestY + chestH * 0.35f),
            EggFx::fade(aura, 0.0f), EggFx::fade(aura, 0.0f),
            EggFx::fade(aura, 0.30f * open), EggFx::fade(aura, 0.30f * open));
    }

    float cardProgress = clampf((t - 1.20f) / 0.55f, 0.0f, 1.0f);
    float cardW = std::min(s.width() * 0.30f, s.px(320.0f));
    float cardH = cardW * 0.54f;

    if (cardProgress > 0.0f) {
        float cardY = EggFx::lerp(chestY + chestH * 0.20f,
                                  chestY - cardH - s.px(10.0f),
                                  EggFx::easeOutBack(cardProgress));
        ImVec2 a(chestX - cardW * 0.5f, cardY);
        ImVec2 b(chestX + cardW * 0.5f, cardY + cardH);

        d->AddRectFilled(a, b, IM_COL32(16, 14, 26, 245), s.px(6.0f));
        d->AddRect(a, b, legendary ? UiColor::yellow : IM_COL32(140, 140, 160, 255),
                   s.px(6.0f), 0, std::max(1.0f, 2.5f * s.scale));

        int stars = legendary ? 5 : 1;
        for (int i = 0; i < stars; ++i) {
            star(d, ImVec2(chestX + (static_cast<float>(i) - (static_cast<float>(stars) - 1.0f) * 0.5f)
                                   * cardW * 0.10f,
                           cardY + cardH * 0.30f),
                 cardW * 0.035f, aura);
        }

        drawTextCentered(d, gFonts.mono, s.px(10.0f), chestX, cardY + cardH * 0.08f,
                         UiColor::muted, legendary ? "LEGENDARY" : "COMMON");
        drawTextCentered(d, gFonts.bodyBold, s.px(19.0f), chestX, cardY + cardH * 0.50f,
                         legendary ? UiColor::yellow : UiColor::grayText,
                         legendary ? "Sendok Bengkok" : "Stiker Kosong");
    }

    EggFx::shadow(d, ImVec2(chestX, groundY + s.px(2.0f)), chestW * 0.55f,
                  IM_COL32(0, 0, 0, 150));

    ImU32 wood = IM_COL32(120, 74, 44, 255);
    ImU32 woodDark = IM_COL32(84, 50, 30, 255);
    ImU32 metal = legendary ? UiColor::yellow : IM_COL32(170, 170, 190, 255);

    ImVec2 bodyA(chestX - chestW * 0.50f + shake, chestY + chestH * 0.36f);
    ImVec2 bodyB(chestX + chestW * 0.50f + shake, chestY + chestH);
    d->AddRectFilled(bodyA, bodyB, wood, s.px(3.0f));
    d->AddRect(bodyA, bodyB, woodDark, s.px(3.0f), 0,
               std::max(1.0f, 2.0f * s.scale));

    float lidLift = open * chestH * 0.42f;
    ImVec2 lid[4] = {
        ImVec2(chestX - chestW * 0.50f + shake, chestY + chestH * 0.36f),
        ImVec2(chestX + chestW * 0.50f + shake, chestY + chestH * 0.36f),
        ImVec2(chestX + chestW * 0.46f + shake, chestY - lidLift),
        ImVec2(chestX - chestW * 0.46f + shake, chestY - lidLift),
    };
    d->AddQuadFilled(lid[0], lid[1], lid[2], lid[3], wood);
    d->AddLine(lid[3], lid[2], metal, std::max(1.5f, 3.0f * s.scale));
    d->AddLine(lid[0], lid[3], woodDark, std::max(1.0f, 2.0f * s.scale));
    d->AddLine(lid[1], lid[2], woodDark, std::max(1.0f, 2.0f * s.scale));

    d->AddRectFilled(ImVec2(chestX - chestW * 0.06f + shake, bodyA.y),
                     ImVec2(chestX + chestW * 0.06f + shake, bodyB.y), metal);
    d->AddRectFilled(ImVec2(chestX - chestW * 0.08f + shake, bodyA.y - chestH * 0.06f),
                     ImVec2(chestX + chestW * 0.08f + shake, bodyA.y + chestH * 0.10f),
                     metal, s.px(2.0f));
    d->AddCircleFilled(ImVec2(chestX + shake, bodyA.y + chestH * 0.08f),
                       std::max(1.5f, s.px(4.0f)), IM_COL32(40, 30, 20, 255));

    if (open > 0.5f) {
        float age = t - 1.0f;
        for (int i = 0; i < 12; ++i) {
            float phase = std::fmod(age * 0.6f + EggFx::hash01(i * 3), 1.0f);
            ImVec2 p(chestX + (EggFx::hash01(i * 7) - 0.5f) * chestW * 1.4f,
                     chestY - phase * s.height() * 0.35f);
            d->AddCircleFilled(p, std::max(1.0f, s.px(2.5f) * (1.0f - phase)),
                               EggFx::fade(aura, (1.0f - phase) * 0.9f));
        }
    }
}
// ---------------------------------------------------------------- pay to win

PayToWinEgg::PayToWinEgg()
    : EasterEgg(
        "MICROTRANSACTION", "PAY TO WIN",
        "Skill? Tidak perlu. Dompet yang menang.") {}

void PayToWinEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    s.backdrop(IM_COL32(6, 20, 14, 255), IM_COL32(2, 8, 6, 255));

    ImDrawList* d = s.draw;
    float t = s.t();

    for (int i = 0; i < 18; ++i) {
        float speed = 0.12f + EggFx::hash01(i * 3) * 0.20f;
        float fy = std::fmod(EggFx::hash01(i * 7) + t * speed, 1.0f);
        float fx = 0.02f + EggFx::hash01(i * 11) * 0.96f;
        ImVec2 c(s.x(fx), EggFx::lerp(s.top() - s.px(20.0f), s.bottom(), fy));
        float spin = std::abs(std::sin(t * 4.0f + static_cast<float>(i)));
        float rx = s.px(7.0f) * (0.35f + 0.65f * spin);
        d->AddEllipseFilled(c, ImVec2(rx, s.px(7.0f)), UiColor::yellow, 0.0f, 20);
        d->AddEllipse(c, ImVec2(rx, s.px(7.0f)), IM_COL32(180, 140, 40, 255),
                      0.0f, 20, std::max(1.0f, 1.5f * s.scale));
    }

    ImVec2 pa(s.x(0.16f), s.top() + s.height() * 0.05f);
    ImVec2 pb(s.x(0.84f), s.bottom() - s.height() * 0.03f);
    d->AddRectFilled(pa, pb, IM_COL32(8, 24, 18, 238), s.px(8.0f));
    d->AddRect(pa, pb, IM_COL32(70, 210, 130, 200), s.px(8.0f), 0,
               std::max(1.0f, 2.0f * s.scale));

    float progress = EggFx::easeOutCubic(clampf((t - 0.35f) / 1.5f, 0.0f, 1.0f));
    long long amount = static_cast<long long>(progress * 12500000.0);

    drawTextCentered(d, gFonts.mono, s.px(11.0f), s.midX(), pa.y + s.px(14.0f),
                     UiColor::muted, "TOTAL SPENT");
    drawTextCentered(d, gFonts.mono, s.px(32.0f), s.midX(), pa.y + s.px(32.0f),
                     UiColor::yellow, formatRupiah(amount));

    const char* labels[3] = { "AIM", "GAMESENSE", "SKILL" };
    float fills[3] = { progress, progress, 0.0f };
    ImU32 colors[3] = { UiColor::green, UiColor::green, UiColor::danger };

    float rowStart = pa.y + s.height() * 0.28f;
    float rowGap = s.height() * 0.072f;
    float barX = pa.x + s.width() * 0.14f;
    float barW = s.width() * 0.32f;

    for (int i = 0; i < 3; ++i) {
        float ry = rowStart + rowGap * static_cast<float>(i);
        drawText(d, gFonts.mono, s.px(13.0f), ImVec2(pa.x + s.px(20.0f), ry),
                 UiColor::soft, labels[i]);
        barTrack(d, ImVec2(barX, ry + s.px(2.0f)),
                 ImVec2(barX + barW, ry + s.px(11.0f)), fills[i],
                 IM_COL32(24, 44, 34, 255), colors[i], s.px(3.0f));

        std::string value = std::to_string(static_cast<int>(fills[i] * 100.0f)) + "%";
        drawText(d, gFonts.mono, s.px(13.0f), ImVec2(barX + barW + s.px(16.0f), ry),
                 i == 2 ? UiColor::danger : UiColor::yellow, value);
    }

    float pulse = 0.5f + 0.5f * std::sin(t * 6.0f);
    ImVec2 buyCenter(s.midX(), pb.y - s.height() * 0.08f);
    float buyW = s.width() * 0.26f;
    float buyH = s.height() * 0.085f;
    ImVec2 buyA(buyCenter.x - buyW * 0.5f, buyCenter.y - buyH * 0.5f);
    ImVec2 buyB(buyCenter.x + buyW * 0.5f, buyCenter.y + buyH * 0.5f);

    d->AddRectFilled(ImVec2(buyA.x, buyA.y + s.px(4.0f)),
                     ImVec2(buyB.x, buyB.y + s.px(4.0f)),
                     IM_COL32(22, 127, 104, 255), s.px(5.0f));
    d->AddRectFilled(buyA, buyB, UiColor::green, s.px(5.0f));
    d->AddRect(buyA, buyB, EggFx::fade(UiColor::white, 0.2f + 0.4f * pulse),
               s.px(5.0f), 0, std::max(1.0f, 2.0f * s.scale));
    drawTextCentered(d, gFonts.bodyBold, s.px(20.0f), buyCenter.x,
                     buyCenter.y - s.px(12.0f), IM_COL32(6, 30, 20, 255), "BUY");

    if (progress >= 1.0f) {
        hudChip(d, s.scale, ImVec2(s.midX(), pa.y + s.px(96.0f)),
                "SKILL NOT INCLUDED", UiColor::danger, UiColor::danger);
    }
}

AceEgg::AceEgg()
    : EasterEgg(
        "ROUND COMPLETE", "ACE!",
        "Lima target, satu pemain. Satu ronde yang sempurna.") {}

void AceEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    s.backdrop(IM_COL32(24, 10, 32, 255), IM_COL32(7, 4, 12, 255));

    ImDrawList* d = s.draw;
    float t = s.t();

    const int n = 5;
    float cardW = std::min(s.width() * 0.155f, s.px(170.0f));
    float cardH = cardW * 1.18f;
    float gap = s.width() * 0.022f;
    float totalW = cardW * static_cast<float>(n) + gap * static_cast<float>(n - 1);
    float startX = s.midX() - totalW * 0.5f;
    float cardY = s.midY() - cardH * 0.52f;
    int killed = 0;

    for (int i = 0; i < n; ++i) {
        float enter = EggFx::easeOutBack(
            clampf((t - static_cast<float>(i) * 0.06f) / 0.32f, 0.0f, 1.0f));
        float killAt = 0.42f + static_cast<float>(i) * 0.28f;
        float age = t - killAt;
        bool dead = age >= 0.0f;
        if (dead)
            ++killed;

        ImVec2 a(startX + static_cast<float>(i) * (cardW + gap), cardY);
        float pop = 0.6f + 0.4f * enter;
        ImVec2 ca(a.x + cardW * 0.5f, a.y + cardH * 0.5f);
        ImVec2 half(cardW * 0.5f * pop, cardH * 0.5f * pop);
        ImVec2 aa(ca.x - half.x, ca.y - half.y);
        ImVec2 bb(ca.x + half.x, ca.y + half.y);

        d->AddRectFilled(aa, bb,
                         dead ? IM_COL32(12, 10, 18, 255) : IM_COL32(40, 32, 62, 255),
                         s.px(5.0f));
        d->AddRect(aa, bb, dead ? IM_COL32(80, 70, 100, 255) : UiColor::pink,
                   s.px(5.0f), 0, std::max(1.0f, 2.0f * s.scale));

        ImU32 bust = dead ? IM_COL32(60, 56, 76, 255) : IM_COL32(190, 160, 220, 255);
        d->AddCircleFilled(ImVec2(ca.x, ca.y - cardH * 0.08f), cardW * 0.17f, bust);
        d->AddEllipseFilled(ImVec2(ca.x, ca.y + cardH * 0.30f),
                            ImVec2(cardW * 0.30f, cardH * 0.18f), bust, 0.0f, 28);

        if (dead) {
            float slash = clampf(age / 0.18f, 0.0f, 1.0f);
            float len = cardW * 1.25f * slash;
            d->AddLine(ImVec2(ca.x - len * 0.5f, ca.y + len * 0.35f),
                       ImVec2(ca.x + len * 0.5f, ca.y - len * 0.35f),
                       EggFx::fade(UiColor::white, 1.0f - clampf(age / 0.5f, 0.0f, 1.0f)),
                       std::max(2.0f, 3.0f * s.scale));

            // Jejak tebasan permanen supaya kartu tetap terbaca "sudah gugur".
            d->AddLine(ImVec2(ca.x - cardW * 0.46f, ca.y + cardH * 0.42f),
                       ImVec2(ca.x + cardW * 0.46f, ca.y - cardH * 0.42f),
                       EggFx::fade(UiColor::danger, 0.45f * slash),
                       std::max(1.5f, 2.0f * s.scale));

            drawTextCentered(d, gFonts.bodyBold, s.px(26.0f), ca.x,
                             ca.y - s.px(13.0f),
                             EggFx::fade(UiColor::danger, 0.85f), "X");
            EggFx::burst(d, ca, age / 0.40f, s.px(4.0f), cardW * 0.55f, 12,
                         UiColor::danger, s.scale, i * 13);
        }

        star(d, ImVec2(ca.x, bb.y + s.px(18.0f)), s.px(8.0f),
             dead ? UiColor::yellow : IM_COL32(70, 60, 90, 255));
    }

    hudChip(d, s.scale, ImVec2(s.midX(), s.top() + s.height() * 0.09f),
            "KILLS " + std::to_string(killed) + " / 5",
            killed >= n ? UiColor::yellow : UiColor::pink,
            killed >= n ? UiColor::yellow : UiColor::soft);

    if (killed >= n) {
        float age = t - (0.42f + 4.0f * 0.28f);
        float pulse = 0.5f + 0.5f * std::sin(t * 6.0f);
        hudChip(d, s.scale, ImVec2(s.midX(), s.bottom() - s.height() * 0.075f),
                "PERFECT ROUND", UiColor::yellow, UiColor::yellow);
        EggFx::glow(d, ImVec2(s.midX(), s.midY()), s.width() * 0.42f,
                    EggFx::fade(UiColor::yellow, 0.05f + 0.05f * pulse), 4);
        if (age > 0.0f && age < 0.8f) {
            EggFx::burst(d, ImVec2(s.midX(), s.midY()), age / 0.8f, s.px(20.0f),
                         s.width() * 0.30f, 26, UiColor::yellow, s.scale, 7);
        }
    }
}

WipeEgg::WipeEgg()
    : EasterEgg(
        "MATCH RESULT", "TEAM WIPED",
        "Seluruh tim tumbang. Atur strategi dan coba lagi.") {}

void WipeEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    s.backdrop(IM_COL32(8, 12, 22, 255), IM_COL32(3, 4, 9, 255));

    ImDrawList* d = s.draw;
    float t = s.t();

    float floorY = s.bottom() - s.height() * 0.10f;
    d->AddLine(ImVec2(s.left(), floorY), ImVec2(s.right(), floorY),
               IM_COL32(80, 100, 140, 90), std::max(1.0f, s.scale));

    // Watermark besar yang samar mengisi ruang kosong di atas jasad.
    drawTextCentered(d, gFonts.serif, std::min(s.px(150.0f), s.width() * 0.16f),
                     s.midX(), s.midY() - s.height() * 0.10f,
                     EggFx::fade(UiColor::danger, 0.07f), "DEFEAT");

    const int n = 4;
    float figH = s.height() * 0.38f;
    float spacing = s.width() * 0.18f;
    float startX = s.midX() - spacing * static_cast<float>(n - 1) * 0.5f;
    int alive = n;

    for (int i = 0; i < n; ++i) {
        float cx = startX + spacing * static_cast<float>(i);
        float downAt = 0.35f + static_cast<float>(i) * 0.30f;
        float fall = clampf((t - downAt) / 0.42f, 0.0f, 1.0f);
        bool dead = t >= downAt;
        if (dead)
            --alive;

        float hp = dead ? 0.0f
                        : 1.0f - clampf((t - (downAt - 0.25f)) / 0.25f, 0.0f, 1.0f);

        // Separuh kiri rebah ke kiri, separuh kanan ke kanan, supaya
        // siluet keempat pemain tidak saling menimpa.
        float flip = (i < n / 2) ? 1.0f : -1.0f;
        float angle = EggFx::easeOutCubic(fall) * 1.45f * flip;
        float cs = std::cos(angle);
        float sn = std::sin(angle);
        ImVec2 torso(cx - 0.55f * sn * figH, floorY - 0.55f * cs * figH);
        ImVec2 head(cx - 0.855f * sn * figH, floorY - 0.855f * cs * figH);

        float barW = figH * 0.40f;
        float barCenterY = head.y - s.height() * 0.065f;
        ImVec2 barL(head.x - barW * 0.5f, barCenterY);
        ImVec2 barR(head.x + barW * 0.5f, barCenterY + s.px(7.0f));

        drawTextCentered(d, gFonts.mono, s.px(11.0f), head.x,
                         barL.y - s.px(15.0f),
                         dead ? EggFx::fade(UiColor::danger, 0.95f) : UiColor::soft,
                         "P" + std::to_string(i + 1));
        barTrack(d, barL, barR, hp, IM_COL32(34, 40, 58, 255),
                 hp > 0.0f ? UiColor::green : UiColor::danger, s.px(2.0f));

        EggFx::shadow(d, ImVec2(cx, floorY + s.px(2.0f)), figH * 0.16f,
                      IM_COL32(0, 0, 0, 120));

        EggFx::FigureStyle style;
        style.fall = EggFx::easeOutCubic(fall) * 1.0f;
        style.flip = flip;
        style.bob = dead ? 0.0f
                         : std::sin(t * 2.0f + static_cast<float>(i)) * 0.01f;
        style.accent = dead ? 0 : IM_COL32(220, 240, 255, 160);

        EggFx::figure(d, ImVec2(cx, floorY), figH,
                      dead ? IM_COL32(84, 90, 116, 255)
                           : IM_COL32(120, 200, 255, 255), style);

        if (fall > 0.30f) {
            float k = clampf((fall - 0.30f) / 0.40f, 0.0f, 1.0f);
            crossMark(d, head, s.px(8.0f), EggFx::fade(UiColor::danger, k),
                      std::max(1.5f, 2.5f * s.scale));
        }

        if (fall > 0.0f && fall < 0.75f) {
            EggFx::burst(d, torso, fall / 0.75f, s.px(3.0f), figH * 0.42f, 10,
                         UiColor::danger, s.scale, i * 17);
        }
    }

    hudChip(d, s.scale, ImVec2(s.midX(), s.top() + s.height() * 0.09f),
            std::to_string(alive) + " / 4 ALIVE",
            alive == 0 ? UiColor::danger : UiColor::green,
            alive == 0 ? UiColor::danger : UiColor::soft);

    if (alive == 0) {
        float age = t - (0.35f + 3.0f * 0.30f);
        float pulse = 0.5f + 0.5f * std::sin(t * 5.0f);
        d->AddRectFilled(s.origin, s.max(),
                         IM_COL32(255, 40, 80, static_cast<int>(8.0f + 8.0f * pulse)));

        if (age > 0.0f && age < 1.0f) {
            EggFx::burst(d, ImVec2(s.midX(), floorY - s.height() * 0.04f),
                         age / 1.0f, s.px(10.0f), s.width() * 0.34f, 18,
                         UiColor::danger, s.scale, 11);
        }
    }
}
// ---------------------------------------------------------------- speedrun

SpeedrunEgg::SpeedrunEgg()
    : EasterEgg(
        "SPLIT COMPLETE", "NEW WORLD RECORD!",
        "Rekor baru! Bahkan loading screen belum selesai.") {}

void SpeedrunEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    s.backdrop(IM_COL32(8, 18, 30, 255), IM_COL32(3, 5, 12, 255));

    ImDrawList* d = s.draw;
    float t = s.t();

    float groundY = s.bottom() - s.height() * 0.12f;
    float race = clampf(t / 2.3f, 0.0f, 1.0f);
    float runnerX = EggFx::lerp(s.left() + s.width() * 0.03f,
                                s.right() - s.width() * 0.06f,
                                EggFx::easeOutCubic(race));
    float figH = s.height() * 0.42f;

    d->AddLine(ImVec2(s.left(), groundY + s.px(2.0f)),
               ImVec2(s.right(), groundY + s.px(2.0f)),
               IM_COL32(120, 200, 255, 100), std::max(1.5f, 2.0f * s.scale));

    const float checkpoints[3] = { 0.32f, 0.62f, 0.90f };
    const char* splitNames[3] = { "CHECKPOINT 1", "CHECKPOINT 2", "FINAL" };

    for (int i = 0; i < 3; ++i) {
        float fx = s.x(checkpoints[i]);
        bool passed = runnerX >= fx;
        ImU32 col = passed ? UiColor::green : IM_COL32(90, 110, 150, 255);
        d->AddLine(ImVec2(fx, groundY), ImVec2(fx, groundY - s.height() * 0.16f),
                   col, std::max(1.0f, 1.5f * s.scale));
        d->AddTriangleFilled(ImVec2(fx, groundY - s.height() * 0.16f),
                             ImVec2(fx + s.px(26.0f), groundY - s.height() * 0.13f),
                             ImVec2(fx, groundY - s.height() * 0.10f), col);
    }

    for (int i = 0; i < 12; ++i) {
        float fy = s.top() + EggFx::hash01(i * 7) * s.height() * 0.8f;
        float len = s.width() * (0.05f + EggFx::hash01(i * 3) * 0.12f);
        float off = std::fmod(t * (0.6f + EggFx::hash01(i * 11)), 1.0f);
        float x0 = s.left() + (off - 0.2f) * s.width();
        d->AddLine(ImVec2(x0, fy), ImVec2(x0 - len, fy),
                   IM_COL32(120, 200, 255, 60), std::max(1.0f, 1.5f * s.scale));
    }

    for (int k = 3; k >= 0; --k) {
        float back = static_cast<float>(k) * s.px(26.0f);
        float alpha = k == 0 ? 1.0f : 0.22f / static_cast<float>(k);
        EggFx::FigureStyle style;
        style.fall = 0.16f;
        style.bob = std::abs(std::sin(t * 14.0f)) * 0.02f;

        EggFx::figure(d, ImVec2(runnerX - back, groundY), figH,
                      EggFx::fade(k == 0 ? UiColor::pink : IM_COL32(255, 63, 210, 255),
                                  alpha), style);
    }

    double total = std::min(static_cast<double>(t) * 9.0, 12.34);
    char clock[32];
    std::snprintf(clock, sizeof(clock), "00:%05.2f", total);
    hudChip(d, s.scale, ImVec2(s.midX(), s.top() + s.height() * 0.09f),
            clock, UiColor::yellow, UiColor::yellow);

    for (int i = 0; i < 3; ++i) {
        if (runnerX < s.x(checkpoints[i]))
            continue;

        char split[32];
        float splitTime = static_cast<float>(checkpoints[i]) * 12.0f;
        std::snprintf(split, sizeof(split), "%s  %05.2f",
                      splitNames[i], splitTime);
        drawText(d, gFonts.mono, s.px(11.0f),
                 ImVec2(s.left(), s.top() + s.height() * (0.055f + static_cast<float>(i) * 0.045f)),
                 i == 2 ? UiColor::danger : UiColor::green, split);
    }

    if (race >= 1.0f) {
        float age = t - 2.3f;
        float pop = EggFx::easeOutBack(clampf(age / 0.5f, 0.0f, 1.0f));
        float badgeW = s.px(190.0f) * pop;
        float badgeH = s.px(30.0f) * pop;

        if (pop > 0.05f) {
            ImVec2 p(s.right() - badgeW * 0.5f, s.top() + s.height() * 0.085f);
            d->AddRectFilled(ImVec2(p.x - badgeW * 0.5f, p.y - badgeH * 0.5f),
                             ImVec2(p.x + badgeW * 0.5f, p.y + badgeH * 0.5f),
                             UiColor::yellow, s.px(4.0f));
            drawTextCentered(d, gFonts.bodyBold, s.px(13.0f), p.x,
                             p.y - s.px(8.0f), IM_COL32(20, 16, 4, 255),
                             "PERSONAL BEST");
        }

        for (int i = 0; i < 3; ++i) {
            EggFx::burst(d, ImVec2(s.x(0.25f + 0.25f * static_cast<float>(i)),
                                   s.top() + s.height() * 0.3f),
                         clampf(age / 1.2f, 0.0f, 1.0f), s.px(6.0f), s.px(90.0f),
                         14, i % 2 == 0 ? UiColor::pink : UiColor::green,
                         s.scale, i * 17);
        }
    }
}
// ---------------------------------------------------------------- toxic

ToxicEgg::ToxicEgg()
    : EasterEgg(
        "CHAT ALERT", "TOXIC LOBBY",
        "Chat sedang ramai. Kamu bisa membungkam semuanya.") {}

void ToxicEgg::onTrigger(double now) {
    EasterEgg::onTrigger(now);
    muted = false;
    mutedAt = -10.0;
}

ImU32 ToxicEgg::titleColor() const { return UiColor::green; }

std::string ToxicEgg::message() const {
    if (muted)
        return "Chat dibisukan. Fokus ke permainan!";
    return EasterEgg::message();
}

void ToxicEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    s.backdrop(IM_COL32(6, 22, 16, 255), IM_COL32(3, 7, 6, 255));

    ImDrawList* d = s.draw;
    float t = s.t();
    float muteMix = muted
        ? clampf(static_cast<float>(ctx.now - mutedAt) / 0.45f, 0.0f, 1.0f)
        : 0.0f;

    for (int i = 0; i < 14; ++i) {
        float speed = 0.10f + EggFx::hash01(i * 3) * 0.10f;
        float fy = std::fmod(EggFx::hash01(i * 7) + t * speed, 1.0f);
        float fx = 0.06f + EggFx::hash01(i * 11) * 0.88f;
        float r = s.px(4.0f + EggFx::hash01(i * 13) * 7.0f);
        ImVec2 c(s.x(fx), EggFx::lerp(s.bottom(), s.top(), fy));
        d->AddCircle(c, r,
                     EggFx::fade(muted ? UiColor::green : IM_COL32(120, 255, 190, 255),
                                 (1.0f - fy) * 0.35f * (1.0f - muteMix * 0.5f)),
                     0, std::max(1.0f, 1.5f * s.scale));
    }

    float chatW = std::min(s.width() * 0.54f, s.px(540.0f));
    float chatH = s.height() * 0.58f;
    ImVec2 a(s.midX() - chatW * 0.5f, s.midY() - chatH * 0.5f);
    ImVec2 b(a.x + chatW, a.y + chatH);

    d->AddRectFilled(a, b, IM_COL32(10, 26, 20, 240), s.px(6.0f));
    d->AddRect(a, b, muted ? UiColor::lineStrong : UiColor::danger, s.px(6.0f), 0,
               std::max(1.0f, 2.0f * s.scale));

    d->AddRectFilled(a, ImVec2(b.x, a.y + chatH * 0.16f),
                     IM_COL32(16, 42, 32, 255), s.px(6.0f));
    drawText(d, gFonts.mono, s.px(11.0f), ImVec2(a.x + s.px(12.0f), a.y + s.px(8.0f)),
             muted ? UiColor::muted : UiColor::dangerSoft,
             muted ? "LOBBY CHAT  [MUTED]" : "LOBBY CHAT  [4 ONLINE]");

    const char* names[4] = { "xX_slayer", "pro_player", "ez_bot", "toxic_main" };
    const char* messages[4] = { "uninstall aja", "report!! report!!", "gg ez", "noob team" };
    static const ImU32 avatarColors[4] = {
        UiColor::danger, UiColor::yellow, UiColor::pink, UiColor::green
    };

    float rowH = chatH * 0.21f;

    for (int i = 0; i < 4; ++i) {
        float appear = 0.20f + static_cast<float>(i) * 0.55f;
        if (t < appear)
            continue;

        float slide = EggFx::easeOutCubic(clampf((t - appear) / 0.25f, 0.0f, 1.0f));
        float rowY = a.y + chatH * 0.21f + rowH * static_cast<float>(i);
        float offset = (1.0f - slide) * s.px(30.0f);
        float alpha = (1.0f - muteMix * 0.65f) * slide;

        ImVec2 avatar(a.x + s.px(14.0f) + offset, rowY + s.px(4.0f));
        d->AddRectFilled(avatar,
                         ImVec2(avatar.x + s.px(18.0f), avatar.y + s.px(18.0f)),
                         EggFx::fade(avatarColors[i], alpha), s.px(3.0f));

        drawText(d, gFonts.bodyBold, s.px(11.0f),
                 ImVec2(avatar.x + s.px(28.0f), rowY),
                 EggFx::fade(UiColor::soft, alpha), names[i]);

        ImVec2 messagePos(avatar.x + s.px(28.0f), rowY + s.px(16.0f));
        drawText(d, gFonts.body, s.px(14.0f), messagePos,
                 EggFx::fade(UiColor::dangerSoft, alpha), messages[i]);

        if (muteMix > 0.05f) {
            float width = calcText(gFonts.body, s.px(14.0f), messages[i]).x;
            d->AddLine(ImVec2(messagePos.x, messagePos.y + s.px(9.0f)),
                       ImVec2(messagePos.x + width, messagePos.y + s.px(9.0f)),
                       EggFx::fade(UiColor::green, muteMix * 0.9f),
                       std::max(1.0f, 2.0f * s.scale));
        }
    }

    if (muteMix > 0.0f) {
        float pop = EggFx::easeOutBack(muteMix);
        float size = s.px(34.0f) * (0.7f + 0.3f * pop);
        drawTextCentered(d, gFonts.bodyBold, size, s.midX(),
                         b.y - chatH * 0.20f - size * 0.5f,
                         EggFx::fade(UiColor::green, clampf(pop, 0.0f, 1.0f)),
                         "MUTED");

        float age = static_cast<float>(ctx.now - mutedAt);
        if (age < 0.6f) {
            float p = age / 0.6f;
            d->AddCircle(ImVec2(s.midX(), s.bottom() + s.px(10.0f)),
                         s.px(30.0f) + s.px(90.0f) * p,
                         EggFx::fade(UiColor::green, 1.0f - p), 0,
                         std::max(1.0f, 2.0f * s.scale));
        }
    }
}

void ToxicEgg::drawFooter(const EggContext& ctx, float y) {
    float centerX = ctx.size.x * 0.5f;
    std::string label = muted ? "Chat dibisukan" : "Mute All";

    float width = calcText(gFonts.bodyBold, 13.0f, label).x + 36.0f;
    ImVec2 buttonMin(centerX - width * 0.5f, y);
    ImVec2 buttonMax(buttonMin.x + width, y + 40.0f);

    ImGui::SetCursorScreenPos(buttonMin);
    bool clicked = ImGui::InvisibleButton("##mute", ImVec2(width, 40.0f));
    bool hovered = ImGui::IsItemHovered() && !muted;

    ctx.draw->AddRectFilled(buttonMin, buttonMax,
                            muted ? UiColor::lineStrong
                                  : (hovered ? UiColor::green : IM_COL32(34, 160, 118, 255)),
                            2.0f);
    ctx.draw->AddRect(buttonMin, buttonMax, UiColor::green, 2.0f, 0, 2.0f);

    drawTextCentered(ctx.draw, gFonts.bodyBold, 13.0f, centerX,
                     y + (40.0f - calcText(gFonts.bodyBold, 13.0f, label).y) * 0.5f,
                     muted ? UiColor::muted : IM_COL32(6, 30, 20, 255), label);

    if (clicked && !muted) {
        muted = true;
        mutedAt = ctx.now;
    }
}
// ---------------------------------------------------------------- combo

ComboEgg::ComboEgg()
    : EasterEgg(
        "INPUT COMBO", "COMBO x1",
        "Tekan Enter berulang kali untuk membangun combo.") {}

void ComboEgg::onTrigger(double now) {
    EasterEgg::onTrigger(now);
    count = 1;
    lastAt = now;
    hitAt = now;
    brokeAt = -10.0;
    broken = false;
}

void ComboEgg::update(const EggContext& ctx) {
    if (ctx.enterPressed) {
        count = std::min(count + 1, 10);
        lastAt = ctx.now;
        hitAt = ctx.now;
        broken = false;
    }

    if (count > 1 && ctx.now - lastAt > 2.0) {
        count = 1;
        if (!broken)
            brokeAt = ctx.now;
        broken = true;
    }
}

void ComboEgg::render(const EggContext& ctx) const {
    Scene s = Scene::from(ctx);
    s.backdrop(IM_COL32(24, 10, 30, 255), IM_COL32(7, 4, 11, 255));

    ImDrawList* d = s.draw;
    float t = s.t();

    double sinceHit = ctx.now - hitAt;
    float kick = clampf(1.0f - static_cast<float>(sinceHit) / 0.26f, 0.0f, 1.0f);
    float jitterX = std::sin(static_cast<float>(sinceHit) * 96.0f) * s.px(7.0f) * kick;
    float jitterY = std::cos(static_cast<float>(sinceHit) * 71.0f) * s.px(4.0f) * kick;

    float cx = s.midX() + jitterX;
    float cy = s.midY() + jitterY - s.height() * 0.04f;

    if (sinceHit >= 0.0 && sinceHit < 0.40) {
        float p = static_cast<float>(sinceHit) / 0.40f;
        d->AddCircle(ImVec2(s.midX(), s.midY() - s.height() * 0.04f),
                     s.width() * 0.08f + s.width() * 0.24f * p,
                     EggFx::fade(UiColor::pink, 1.0f - p), 0,
                     std::max(1.5f, 3.0f * s.scale));
        EggFx::burst(d, ImVec2(s.midX(), s.midY()), p, s.px(20.0f),
                     s.width() * 0.20f, 20, UiColor::pink, s.scale, 5);
    }

    int damage = count * 137;
    drawTextCentered(d, gFonts.mono, s.px(12.0f), cx, cy - s.px(106.0f),
                     UiColor::muted, "TOTAL DAMAGE");
    drawTextCentered(d, gFonts.bodyBold, s.px(92.0f) * (1.0f + 0.10f * kick), cx,
                     cy - s.px(74.0f),
                     count >= 10 ? UiColor::yellow : UiColor::ink,
                     std::to_string(damage));

    hudChip(d, s.scale, ImVec2(s.left() + s.width() * 0.10f, cy),
            "x" + std::to_string(count), UiColor::pink, UiColor::pink);

    float pipY = s.bottom() - s.height() * 0.12f;
    float pipW = std::min(s.width() * 0.045f, s.px(46.0f));
    float pipGap = pipW * 0.22f;
    float totalW = pipW * 10.0f + pipGap * 9.0f;
    float startX = s.midX() - totalW * 0.5f;

    for (int i = 0; i < 10; ++i) {
        ImVec2 a(startX + static_cast<float>(i) * (pipW + pipGap), pipY);
        ImVec2 b(a.x + pipW, pipY + s.px(9.0f));
        d->AddRectFilled(a, b, i < count ? UiColor::pink : IM_COL32(48, 30, 58, 255),
                         s.px(2.0f));
    }

    float remain = count <= 1
        ? 1.0f
        : clampf(1.0f - static_cast<float>(ctx.now - lastAt) / 2.0f, 0.0f, 1.0f);
    float barY = pipY + s.px(18.0f);
    barTrack(d, ImVec2(s.midX() - totalW * 0.5f, barY),
             ImVec2(s.midX() + totalW * 0.5f, barY + s.px(5.0f)), remain,
             IM_COL32(40, 24, 50, 255),
             remain < 0.35f ? UiColor::danger : UiColor::yellow, s.px(2.0f));

    if (count >= 10) {
        hudChip(d, s.scale, ImVec2(s.right() - s.width() * 0.10f, cy),
                "MAX COMBO", UiColor::yellow, UiColor::yellow);
        EggFx::burst(d, ImVec2(s.x(0.30f), s.top() + s.height() * 0.30f),
                     std::fmod(t, 0.9f) / 0.9f, s.px(4.0f), s.px(80.0f), 14,
                     UiColor::pink, s.scale, 21);
    }

    if (broken && ctx.now - brokeAt < 0.9) {
        float age = static_cast<float>(ctx.now - brokeAt);
        float k = 1.0f - clampf(age / 0.9f, 0.0f, 1.0f);
        d->AddRectFilled(s.origin, s.max(),
                         IM_COL32(255, 40, 80, static_cast<int>(k * 40.0f)));
        drawTextCentered(d, gFonts.bodyBold, s.px(24.0f), s.midX(),
                         s.bottom() - s.height() * 0.22f,
                         EggFx::fade(UiColor::danger, k), "COMBO BREAK");
    }
}

void ComboEgg::drawFooter(const EggContext& ctx, float y) {
    drawTextCentered(ctx.draw, gFonts.body, 13.0f, ctx.size.x * 0.5f, y,
                     UiColor::soft,
                     "Tekan Enter untuk menaikkan combo. Jangan diam selama 2 detik!");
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
