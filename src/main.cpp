#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>

#include "EasterEgg.hpp"
#include "RedBlackTree.hpp"

class MissionEgg : public EasterEgg {
public:
    void render() const override {
        std::cout << "\n[MISSION PASSED]\n";
        std::cout << "Respect +  |  CLUTCH ACHIEVED\n";
        std::cout << "      /\\_/\\\n";
        std::cout << "     ( o.o )\n";
        std::cout << "      > ^ <\n";
    }
};

class DefeatEgg : public EasterEgg {
public:
    void render() const override {
        std::cout << "\nDEFEAT\n";
        std::cout << "[========  RAGE QUIT  ========]\n";
        std::cout << "Tekan ESC untuk tenang dulu.\n";
    }
};

class PixelEgg : public EasterEgg {
public:
    void render() const override {
        std::cout << "\n[PLAYER RESPAWN]\n";
        std::cout << "  O  \n";
        std::cout << " /|\\ <- karakter kembali ke checkpoint\n";
        std::cout << " / \\ \n";
        std::cout << "Respawn dalam 3... 2... 1...\n";
    }
};

class SecretEgg : public EasterEgg {
private:
    std::string trigger;

public:
    explicit SecretEgg(const std::string& phrase) : trigger(phrase) {}

    void render() const override {
        std::cout << "\n[SECRET EASTER EGG UNLOCKED]\n";
        if (trigger == "gg ez") {
            std::cout << "GG EZ? Victory dance unlocked. Respect lawan juga!\n";
        } else if (trigger == "one tap") {
            std::cout << "ONE TAP! Headshot sempurna. Akurasi +100.\n";
        } else if (trigger == "boss fight") {
            std::cout << "BOSS FIGHT! Boss muncul. Panggil party-mu!\n";
        } else {
            std::cout << "↑ ↑ ↓ ↓ ← → ← → - Kode rahasia ditemukan!\n";
        }
    }
};

static bool searchSecretEgg(const std::string& input) {
    if (input != "gg ez" && input != "one tap" &&
        input != "boss fight" && input != "konami code")
        return false;

    SecretEgg egg(input);
    egg.render();
    return true;
}

static std::string trim(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start])))
        ++start;
    std::size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1])))
        --end;
    return text.substr(start, end - start);
}

static std::string lowercase(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

static void printEntry(const std::string& key, const std::string& meaning) {
    std::cout << "  " << key << " -> " << meaning << '\n';
}

static void seedDictionary(RedBlackTree& tree) {
    tree.insert("clutch", "menang atau menyelesaikan situasi sulit di akhir pertandingan", new MissionEgg());
    tree.insert("smurf", "akun baru milik pemain berpengalaman", nullptr);
    tree.insert("rage quit", "meninggalkan permainan karena marah", new DefeatEgg());
    tree.insert("nerf", "penurunan kekuatan karakter atau item", nullptr);
    tree.insert("afk", "jauh dari keyboard atau tidak aktif", nullptr);
    tree.insert("gank", "serangan mendadak kelompok terhadap satu pemain", nullptr);
    tree.insert("respawn", "memunculkan kembali karakter setelah kalah", new PixelEgg());
    tree.insert("buff", "peningkatan kekuatan karakter atau item", nullptr);
    tree.insert("lag", "keterlambatan respons akibat masalah jaringan", nullptr);
    tree.insert("ping", "ukuran waktu respons koneksi", nullptr);
    tree.insert("carry", "memimpin tim menuju kemenangan", new MissionEgg());
    tree.insert("camping", "berlama-lama menunggu musuh di satu posisi", nullptr);
    tree.insert("grind", "mengulang aktivitas untuk mendapatkan kemajuan", nullptr);
    tree.insert("meta", "strategi atau build yang paling efektif saat ini", nullptr);
    tree.insert("rank", "tingkat atau peringkat kompetitif pemain", nullptr);
    tree.insert("objective", "target permainan yang perlu diamankan tim", nullptr);
    tree.insert("farming", "mengumpulkan gold, XP, atau sumber daya", nullptr);
    tree.insert("feed", "sering tereliminasi hingga memberi keuntungan lawan", nullptr);
    tree.insert("noob", "pemain baru atau belum mahir bermain", nullptr);
    tree.insert("cooldown", "waktu tunggu sebelum skill dapat digunakan kembali", nullptr);
}

static void clearScreen() {
    std::cout << "\033[2J\033[H";
}

int main() {
    RedBlackTree gaming;
    seedDictionary(gaming);

    while (true) {
        clearScreen();
        std::cout << "========================================\n";
        std::cout << "          GAMERS ASSEMBLE\n";
        std::cout << "========================================\n";
        std::cout << "1. Cari istilah gaming\n";
        std::cout << "2. Tampilkan seluruh istilah\n";
        std::cout << "3. Tambah istilah baru\n";
        std::cout << "4. Keluar\n";
        std::cout << "\nPilihan: ";

        std::string choice;
        std::getline(std::cin, choice);
        choice = trim(choice);

        if (choice == "1") {
            std::cout << "\nMasukkan istilah: ";
            std::string input;
            std::getline(std::cin, input);
            input = lowercase(trim(input));

            std::string meaning;
            EasterEgg* gimmick = nullptr;
            if (searchSecretEgg(input)) {
                std::cout << "\nKamu menemukan event rahasia!\n";
            } else if (gaming.search(input, meaning, gimmick)) {
                std::cout << "\nHasil: " << input << " -> " << meaning << '\n';
                if (gimmick)
                    gimmick->render();
            } else {
                std::cout << "\nIstilah \"" << input << "\" tidak ditemukan.\n";
            }
            std::cout << "\nTekan Enter untuk kembali...";
            std::getline(std::cin, input);
        } else if (choice == "2") {
            std::cout << "\nDaftar istilah gaming:\n";
            gaming.forEach(printEntry);
            std::cout << "\nTekan Enter untuk kembali...";
            std::string input;
            std::getline(std::cin, input);
        } else if (choice == "3") {
            std::cout << "\nIstilah: ";
            std::string key;
            std::getline(std::cin, key);
            std::cout << "Arti: ";
            std::string meaning;
            std::getline(std::cin, meaning);
            key = lowercase(trim(key));
            meaning = trim(meaning);

            if (key.empty() || meaning.empty())
                std::cout << "\nIstilah dan arti tidak boleh kosong.\n";
            else {
                gaming.insert(key, meaning);
                std::cout << "\nIstilah berhasil ditambahkan.\n";
            }
            std::cout << "\nTekan Enter untuk kembali...";
            std::string input;
            std::getline(std::cin, input);
        } else if (choice == "4") {
            std::cout << "\nGG! Sampai jumpa, gamer.\n";
            break;
        } else {
            std::cout << "\nPilihan tidak valid.\n";
            std::string input;
            std::getline(std::cin, input);
        }
    }
    return 0;
}