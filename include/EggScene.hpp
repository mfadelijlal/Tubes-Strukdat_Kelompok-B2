#pragma once

#include <algorithm>
#include <cmath>
#include <string>

#include "imgui.h"

#include "DrawUtils.hpp"
#include "EggContext.hpp"
#include "UiTheme.hpp"


namespace EggFx {

constexpr float kPi = 3.14159265358979f;

inline float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

inline float easeOutCubic(float t) {
    t = clampf(t, 0.0f, 1.0f);
    float inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}

inline float easeOutQuint(float t) {
    t = clampf(t, 0.0f, 1.0f);
    float inv = 1.0f - t;
    return 1.0f - inv * inv * inv * inv * inv;
}

inline float easeOutBack(float t) {
    t = clampf(t, 0.0f, 1.0f);
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    float u = t - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

// Deterministic pseudo-random 0..1 supaya partikel tidak berkedip tiap frame.
inline float hash01(int n) {
    unsigned int x = static_cast<unsigned int>(n) * 747796405u + 2891336453u;
    x = ((x >> ((x >> 28u) + 4u)) ^ x) * 277803737u;
    x = (x >> 22u) ^ x;
    return static_cast<float>(x & 0xFFFFFFu) / static_cast<float>(0xFFFFFFu);
}

// Kalikan alpha asli warna dengan faktor 0..1.
inline ImU32 fade(ImU32 col, float alpha) {
    float base = static_cast<float>((col >> IM_COL32_A_SHIFT) & 0xFF) / 255.0f;
    float value = clampf(alpha, 0.0f, 1.0f) * base;
    ImU32 a = static_cast<ImU32>(value * 255.0f + 0.5f);
    return (col & ~IM_COL32_A_MASK) | (a << IM_COL32_A_SHIFT);
}

inline void glow(ImDrawList* draw, ImVec2 center, float radius, ImU32 col,
                 int layers = 4, float strength = 0.16f) {
    // Banyak cincin tipis supaya gradasinya halus (bukan cincin bergaris).
    int steps = std::max(16, layers * 8);
    float per = clampf(strength / static_cast<float>(steps), 0.0f, 1.0f);

    for (int i = steps; i >= 1; --i) {
        float t = static_cast<float>(i) / static_cast<float>(steps);
        draw->AddCircleFilled(center, radius * t, fade(col, per), 0);
    }
}

inline void shadow(ImDrawList* draw, ImVec2 feet, float width, ImU32 col) {
    draw->AddEllipseFilled(feet, ImVec2(width, width * 0.22f), col, 0.0f, 24);
}

inline void crosshair(ImDrawList* draw, ImVec2 c, float r, ImU32 col,
                      float thickness, float gap) {
    draw->AddLine(ImVec2(c.x - r, c.y), ImVec2(c.x - gap, c.y), col, thickness);
    draw->AddLine(ImVec2(c.x + gap, c.y), ImVec2(c.x + r, c.y), col, thickness);
    draw->AddLine(ImVec2(c.x, c.y - r), ImVec2(c.x, c.y - gap), col, thickness);
    draw->AddLine(ImVec2(c.x, c.y + gap), ImVec2(c.x, c.y + r), col, thickness);
    draw->AddCircle(c, gap * 0.6f, fade(col, 0.75f), 0, thickness);
}

inline void brackets(ImDrawList* draw, ImVec2 a, ImVec2 b, ImU32 col,
                     float length, float thickness) {
    draw->AddLine(a, ImVec2(a.x + length, a.y), col, thickness);
    draw->AddLine(a, ImVec2(a.x, a.y + length), col, thickness);
    draw->AddLine(ImVec2(b.x, a.y), ImVec2(b.x - length, a.y), col, thickness);
    draw->AddLine(ImVec2(b.x, a.y), ImVec2(b.x, a.y + length), col, thickness);
    draw->AddLine(ImVec2(a.x, b.y), ImVec2(a.x + length, b.y), col, thickness);
    draw->AddLine(ImVec2(a.x, b.y), ImVec2(a.x, b.y - length), col, thickness);
    draw->AddLine(b, ImVec2(b.x - length, b.y), col, thickness);
    draw->AddLine(b, ImVec2(b.x, b.y - length), col, thickness);
}

inline void bar(ImDrawList* draw, ImVec2 a, ImVec2 b, float fill,
                ImU32 track, ImU32 col, float rounding = 2.0f) {
    draw->AddRectFilled(a, b, track, rounding);
    float width = (b.x - a.x) * clampf(fill, 0.0f, 1.0f);
    if (width > 1.0f)
        draw->AddRectFilled(a, ImVec2(a.x + width, b.y), col, rounding);
}

// Ledakan partikel melingkar. progress 0..1.
inline void burst(ImDrawList* draw, ImVec2 c, float progress, float innerR,
                  float outerR, int count, ImU32 col, float sizeScale = 1.0f,
                  int seed = 0) {
    if (progress <= 0.0f || progress >= 1.0f)
        return;

    float p = easeOutCubic(progress);
    float alpha = 1.0f - progress;

    for (int i = 0; i < count; ++i) {
        float angle = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(count)
            + hash01(i + seed) * 0.8f;
        float spread = 0.55f + hash01(i * 7 + seed) * 0.75f;
        float dist = lerp(innerR, outerR, p) * spread;
        float size = lerp(4.2f, 1.1f, p) * sizeScale;
        ImVec2 point(c.x + std::cos(angle) * dist, c.y + std::sin(angle) * dist);
        draw->AddCircleFilled(point, size, fade(col, alpha));
    }
}

inline void shards(ImDrawList* draw, ImVec2 c, float progress, int count,
                   float distance, float size, ImU32 col, int seed = 0) {
    if (progress <= 0.0f || progress >= 1.0f)
        return;

    float p = easeOutCubic(progress);
    float alpha = 1.0f - progress;

    for (int i = 0; i < count; ++i) {
        float angle = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(count)
            + hash01(i + seed) * 0.5f;
        ImVec2 point(
            c.x + std::cos(angle) * distance * p,
            c.y + std::sin(angle) * distance * p + progress * progress * size * 4.0f
        );
        float s = size * (0.6f + hash01(i * 3 + seed) * 0.8f);
        draw->AddQuadFilled(
            ImVec2(point.x - s, point.y - s * 0.4f),
            ImVec2(point.x + s, point.y - s),
            ImVec2(point.x + s, point.y + s * 0.6f),
            ImVec2(point.x - s * 0.5f, point.y + s),
            fade(col, alpha));
    }
}

struct FigureStyle {
    float fall = 0.0f;    // 0 berdiri, 1 jatuh rebah
    float armLift = 0.0f; // 0 tangan ke bawah, 1 tangan ke atas
    float bob = 0.0f;     // offset vertikal dalam satuan tinggi badan
    float flip = 1.0f;    // -1 membuat siluet jatuh ke arah berlawanan
    ImU32 accent = 0;     // garis visor; 0 = tanpa aksen
};

// Siluet karakter sederhana: kepala, badan, dua lengan, dua kaki.
inline void figure(ImDrawList* draw, ImVec2 feet, float h, ImU32 col,
                   const FigureStyle& style = FigureStyle()) {
    if (h <= 1.0f)
        return;

    float angle = style.fall * 1.45f * (style.flip < 0.0f ? -1.0f : 1.0f);
    float cs = std::cos(angle);
    float sn = std::sin(angle);

    feet.y -= style.bob * h;

    auto P = [&](float lx, float ly) {
        return ImVec2(
            feet.x + (lx * cs - ly * sn) * h,
            feet.y - (lx * sn + ly * cs) * h
        );
    };

    float limb = h * 0.105f;

    // kaki
    draw->AddLine(P(-0.075f, 0.42f), P(-0.105f, 0.02f), col, limb);
    draw->AddLine(P(0.075f, 0.42f), P(0.105f, 0.02f), col, limb);

    // lengan (bisa diangkat untuk selebrasi)
    float handY = lerp(0.44f, 0.99f, clampf(style.armLift, 0.0f, 1.0f));
    float handX = lerp(0.26f, 0.20f, clampf(style.armLift, 0.0f, 1.0f));
    draw->AddLine(P(-0.175f, 0.72f), P(-handX, handY), col, limb * 0.86f);
    draw->AddLine(P(0.175f, 0.72f), P(handX, handY), col, limb * 0.86f);

    // badan
    draw->AddQuadFilled(
        P(-0.195f, 0.40f), P(0.195f, 0.40f),
        P(0.165f, 0.75f), P(-0.165f, 0.75f), col);

    // leher + kepala
    draw->AddLine(P(0.0f, 0.74f), P(0.0f, 0.79f), col, limb * 0.7f);
    draw->AddCircleFilled(P(0.0f, 0.855f), h * 0.108f, col, 20);

    if (style.accent != 0) {
        draw->AddLine(P(-0.072f, 0.875f), P(0.072f, 0.875f),
                      style.accent, std::max(1.0f, h * 0.028f));
    }
}

// Kotak transisi hitam transparan di tepi layar, memberi fokus ke tengah.
inline void vignette(ImDrawList* draw, ImVec2 a, ImVec2 b, float strength = 0.55f) {
    float w = b.x - a.x;
    float h = b.y - a.y;
    int alpha = static_cast<int>(clampf(strength, 0.0f, 1.0f) * 255.0f);

    draw->AddRectFilledMultiColor(
        a, ImVec2(b.x, a.y + h * 0.16f),
        IM_COL32(0, 0, 0, alpha), IM_COL32(0, 0, 0, alpha),
        IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, 0));
    draw->AddRectFilledMultiColor(
        ImVec2(a.x, b.y - h * 0.16f), b,
        IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, 0),
        IM_COL32(0, 0, 0, alpha), IM_COL32(0, 0, 0, alpha));
    draw->AddRectFilledMultiColor(
        a, ImVec2(a.x + w * 0.12f, b.y),
        IM_COL32(0, 0, 0, alpha), IM_COL32(0, 0, 0, 0),
        IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, alpha));
    draw->AddRectFilledMultiColor(
        ImVec2(b.x - w * 0.12f, a.y), b,
        IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, alpha),
        IM_COL32(0, 0, 0, alpha), IM_COL32(0, 0, 0, 0));
}

// Bingkai scene dipakai sebagai latar semua egg.
struct Scene {
    ImDrawList* draw = nullptr;
    ImVec2 origin = ImVec2(0.0f, 0.0f);
    ImVec2 size = ImVec2(1.0f, 1.0f);
    float scale = 1.0f;
    double time = 0.0;

    static Scene from(const EggContext& ctx) {
        Scene scene;
        scene.draw = ctx.draw;
        scene.origin = ctx.pos;
        scene.size = ctx.size;
        scene.time = ctx.elapsed;
        scene.scale = clampf(
            std::min(ctx.size.x / 1200.0f, ctx.size.y / 820.0f),
            0.5f, 2.5f);
        return scene;
    }

    float x(float fraction) const { return origin.x + size.x * fraction; }
    float y(float fraction) const { return origin.y + size.y * fraction; }
    ImVec2 at(float fx, float fy) const { return ImVec2(x(fx), y(fy)); }
    ImVec2 max() const { return ImVec2(origin.x + size.x, origin.y + size.y); }

    float t() const { return static_cast<float>(time); }
    float px(float value) const { return value * scale; }

    // Area bebas: di atas dipakai kicker/judul/pesan, di bawah dipakai footer.
    float top() const { return y(0.305f); }
    float bottom() const { return y(0.915f); }
    float left() const { return x(0.055f); }
    float right() const { return x(0.945f); }
    float midX() const { return x(0.5f); }
    float midY() const { return (top() + bottom()) * 0.5f; }
    float height() const { return bottom() - top(); }
    float width() const { return right() - left(); }

    void backdrop(ImU32 topColor, ImU32 bottomColor) const {
        draw->AddRectFilledMultiColor(
            origin, max(), topColor, topColor, bottomColor, bottomColor);
    }
};

inline void backdrop(Scene& s, ImU32 topColor, ImU32 bottomColor) {
    s.backdrop(topColor, bottomColor);
}

inline void scanlines(const Scene& s, float alpha, float step = 5.0f) {
    int a = static_cast<int>(clampf(alpha, 0.0f, 1.0f) * 255.0f);
    if (a <= 0)
        return;

    for (float sy = s.origin.y; sy < s.max().y; sy += step)
        s.draw->AddLine(ImVec2(s.origin.x, sy), ImVec2(s.max().x, sy),
                        IM_COL32(255, 255, 255, a), 1.0f);
}

// Keycap arcade dengan animasi tekan.
inline void keycap(ImDrawList* draw, ImVec2 center, float w, float h,
                   float press, ImU32 face, ImU32 edge, const std::string& glyph,
                   ImFont* font, float glyphSize, ImU32 textColor) {
    float lift = (1.0f - clampf(press, 0.0f, 1.0f)) * h * 0.20f;
    ImVec2 a(center.x - w * 0.5f, center.y - h * 0.5f + lift);
    ImVec2 b(center.x + w * 0.5f, center.y + h * 0.5f + lift);

    draw->AddRectFilled(ImVec2(a.x, a.y + h * 0.12f), ImVec2(b.x, b.y + h * 0.12f),
                        edge, h * 0.14f);
    draw->AddRectFilled(a, b, face, h * 0.14f);
    draw->AddRect(a, b, fade(edge, 1.0f), h * 0.14f, 0, std::max(1.0f, h * 0.035f));

    ImVec2 glyphSizePx = calcText(font, glyphSize, glyph);
    drawText(draw, font, glyphSize, ImVec2(
        center.x - glyphSizePx.x * 0.5f,
        a.y + (h - glyphSizePx.y) * 0.5f), textColor, glyph);
}

// Chip HUD kecil (latar gelap + border tipis).
inline void chip(ImDrawList* draw, ImVec2 center, float w, float h,
                 ImU32 fill, ImU32 border, const std::string& text,
                 ImFont* font, float size, ImU32 textColor) {
    ImVec2 a(center.x - w * 0.5f, center.y - h * 0.5f);
    ImVec2 b(center.x + w * 0.5f, center.y + h * 0.5f);
    draw->AddRectFilled(a, b, fill, h * 0.28f);
    draw->AddRect(a, b, border, h * 0.28f, 0, std::max(1.0f, h * 0.05f));

    ImVec2 ts = calcText(font, size, text);
    drawText(draw, font, size,
             ImVec2(center.x - ts.x * 0.5f, center.y - ts.y * 0.5f),
             textColor, text);
}

}
