#include "EggEvents.hpp"

#include <cstdlib>

#include "AppState.hpp"
#include "imgui.h"

namespace {

const EggEvent kEvents[] = {
    { "clutch", "MISSION PASSED", "CLUTCH!", "★ RESPECT + ★",
      "Satu lawan tersisa. Tim menang di detik terakhir!", false },
    { "defeat", "MATCH RESULT", "DEFEAT", "GAME OVER",
      "Rage quit terdeteksi. Tarik napas, lalu coba lagi.", false },
    { "respawn", "CHECKPOINT", "PLAYER RESPAWN",
      "  ███  \n █ ● █ \n  █▀█  \n  ▀ ▀  ",
      "Karakter kembali! Kamu punya kesempatan kedua.", false },
    { "reflex", "BONUS ROUND", "GANK INCOMING!", "TARGET LOCKED",
      "Kejar target dan tekan tombol HIT sebelum hitung mundur habis.", false },
    { "gg", "HIDDEN EASTER EGG", "GG EZ?", "┏(^0^)┛",
      "Victory dance terbuka. Jangan lupa tetap respect lawan.", false },
    { "headshot", "HIDDEN EASTER EGG", "ONE TAP!", "╾━╤デ╦︻",
      "Headshot sempurna! Akurasi +100.", true },
    { "boss", "HIDDEN EASTER EGG", "BOSS FIGHT", "  ▄═╤══ ◉",
      "Boss muncul! Siapkan strategi dan panggil party-mu.", false },
    { "konami", "HIDDEN EASTER EGG", "CHEAT CODE?", "↑ ↑ ↓ ↓ ← → ← →",
      "Kode rahasia ditemukan. Kamu benar-benar gamer sejati.", false },
    { "ultimate", "POWER UP", "ULTIMATE READY!", "✦ CHARGING ✦",
      "Energi penuh! Saatnya membalikkan keadaan.", true },
    { "glitch", "SIGNAL LOST", "GLITCH!", "#@%&  SYSTEM ERROR  &%#@",
      "Realitas game sempat tersendat. Sinkronisasi ulang...", true },
    { "lootbox", "MYSTERY DROP", "LOOT BOX", "?",
      "Peti terbuka! Hasil undianmu:", true },
    { "paytowin", "MICROTRANSACTION", "PAY TO WIN", "Rp0",
      "Skill? Tidak perlu. Dompet yang menang.", true },
    { "ace", "ROUND COMPLETE", "ACE!", "★★★★★",
      "Lima target, satu pemain. Satu ronde yang sempurna.", true },
    { "wipe", "MATCH RESULT", "TEAM WIPED", "Coba lagi nanti.",
      "Seluruh tim tumbang. Atur strategi dan coba lagi.", true },
    { "speedrun", "SPLIT COMPLETE", "NEW WORLD RECORD!", "00:00.00",
      "Rekor baru! Bahkan loading screen belum selesai.", true },
    { "toxic", "CHAT ALERT", "TOXIC LOBBY", "MUTE ALL",
      "Chat sedang ramai. Kamu bisa membungkam semuanya.", true },
    { "combo", "INPUT COMBO", "COMBO x1", "ENTER!",
      "Tekan Enter berulang kali untuk membangun combo.", true }
};

}

const EggEvent* findEggEvent(const std::string& type) {
    for (const EggEvent& event : kEvents) {
        if (event.type == type)
            return &event;
    }
    return nullptr;
}

const char* secretEggType(const std::string& key) {
    if (key == "gg ez") return "gg";
    if (key == "one tap") return "headshot";
    if (key == "boss fight") return "boss";
    if (key == "konami code") return "konami";
    if (key == "headshot") return "headshot";
    if (key == "ultimate") return "ultimate";
    if (key == "glitch") return "glitch";
    if (key == "loot box") return "lootbox";
    if (key == "pay to win") return "paytowin";
    if (key == "ace") return "ace";
    if (key == "wipe") return "wipe";
    if (key == "speedrun") return "speedrun";
    if (key == "toxic") return "toxic";
    if (key == "combo") return "combo";
    return nullptr;
}

void triggerEgg(const std::string& type) {
    const EggEvent* event = findEggEvent(type);

    if (!event)
        return;

    showEgg = true;
    eggType = event->type;
    eggKicker = event->kicker;
    eggTitle = event->title;
    eggArt = event->art;
    eggMessage = event->message;
    eggHasScene = event->hasScene;

    eggOpenedAt = ImGui::GetTime();
    eggToxicMuted = false;
    comboCount = 1;
    comboLastAt = ImGui::GetTime();
    lootRoll = (std::rand() % 100 < 8) ? 0 : 1; // 0 = common, 1 = legendary
}
