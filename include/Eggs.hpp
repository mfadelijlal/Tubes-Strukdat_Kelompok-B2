#pragma once

#include <string>

#include "EasterEgg.hpp"

// Satu class per aksi Easter Egg. Metadata (kicker/title/art/message/scene)
// diisi di constructor dari data yang dulu berada di array kEvents[].
// State yang dulu global (combo, mute, loot roll) sekarang menjadi member.

class ClutchEgg : public EasterEgg {
public:
    ClutchEgg();
    void render(const EggContext& ctx) const override;
};

class DefeatEgg : public EasterEgg {
public:
    DefeatEgg();
    void render(const EggContext& ctx) const override;
    ImU32 accent() const override;
    ImU32 titleColor() const override;
    ImU32 kickerColor() const override;
};

class RespawnEgg : public EasterEgg {
public:
    RespawnEgg();
    void render(const EggContext& ctx) const override;
    ImU32 accent() const override;
};

class ReflexEgg : public EasterEgg {
public:
    ReflexEgg();
    void render(const EggContext& ctx) const override;
    ImU32 accent() const override;
};

class GgEgg : public EasterEgg {
public:
    GgEgg();
    void render(const EggContext& ctx) const override;
};

class HeadshotEgg : public EasterEgg {
public:
    HeadshotEgg();
    void render(const EggContext& ctx) const override;
};

class BossEgg : public EasterEgg {
public:
    BossEgg();
    void render(const EggContext& ctx) const override;
    ImU32 accent() const override;
    ImU32 titleColor() const override;
};

class KonamiEgg : public EasterEgg {
public:
    KonamiEgg();
    void render(const EggContext& ctx) const override;
};

class UltimateEgg : public EasterEgg {
public:
    UltimateEgg();
    void render(const EggContext& ctx) const override;
};

class GlitchEgg : public EasterEgg {
public:
    GlitchEgg();
    void render(const EggContext& ctx) const override;
    ImU32 titleColor() const override;
    bool glitchStyle() const override;
};

class LootBoxEgg : public EasterEgg {
public:
    LootBoxEgg();
    void onTrigger(double now) override;
    void render(const EggContext& ctx) const override;

private:
    int roll = 1; // 0 = common, 1 = legendary
};

class PayToWinEgg : public EasterEgg {
public:
    PayToWinEgg();
    void render(const EggContext& ctx) const override;
};

class AceEgg : public EasterEgg {
public:
    AceEgg();
    void render(const EggContext& ctx) const override;
};

class WipeEgg : public EasterEgg {
public:
    WipeEgg();
    void render(const EggContext& ctx) const override;
};

class SpeedrunEgg : public EasterEgg {
public:
    SpeedrunEgg();
    void render(const EggContext& ctx) const override;
};

class ToxicEgg : public EasterEgg {
public:
    ToxicEgg();
    void onTrigger(double now) override;
    void render(const EggContext& ctx) const override;
    void drawFooter(const EggContext& ctx, float y) override;
    std::string message() const override;
    ImU32 titleColor() const override;

private:
    bool muted = false;
};

class ComboEgg : public EasterEgg {
public:
    ComboEgg();
    void onTrigger(double now) override;
    void update(const EggContext& ctx) override;
    void render(const EggContext& ctx) const override;
    void drawFooter(const EggContext& ctx, float y) override;
    std::string title() const override;
    std::string message() const override;

private:
    int count = 1;
    double lastAt = 0.0;
    bool broken = false;
};
