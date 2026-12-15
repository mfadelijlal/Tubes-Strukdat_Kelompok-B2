#include "EggEvents.hpp"

#include "EggRegistry.hpp"
#include "Eggs.hpp"

void registerAllEggs(EggRegistry& registry) {
    // Frasa dibuat unik terhadap kamus biasa: "clutch" dan "respawn" sudah
    // menjadi istilah kamus, jadi pemicunya memakai frasa yang lebih spesifik
    // agar pencarian istilah normal tidak ikut tertutup.
    registry.add("clutch or kick", new ClutchEgg());
    registry.add("defeat", new DefeatEgg());
    registry.add("respawn point", new RespawnEgg());
    registry.add("reflex", new ReflexEgg());

    registry.add("gg ez", new GgEgg());

    // Dua frasa berbagi satu instance HeadshotEgg.
    HeadshotEgg* headshot = new HeadshotEgg();
    registry.add("one tap", headshot);
    registry.add("headshot", headshot);

    registry.add("boss fight", new BossEgg());
    registry.add("konami code", new KonamiEgg());
    registry.add("ultimate", new UltimateEgg());
    registry.add("glitch", new GlitchEgg());
    registry.add("loot box", new LootBoxEgg());
    registry.add("pay to win", new PayToWinEgg());
    registry.add("ace", new AceEgg());
    registry.add("wipe", new WipeEgg());
    registry.add("speedrun", new SpeedrunEgg());
    registry.add("toxic", new ToxicEgg());
    registry.add("combo", new ComboEgg());
}
