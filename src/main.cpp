#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <string>

#include "EasterEgg.hpp"
#include "RedBlackTree.hpp"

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

static bool seedDictionary(RedBlackTree& tree, std::string& dataPath) {
    std::ifstream input(dataPath);
    if (!input) {
        input.clear();
        dataPath = "../data/gaming_terms.txt";
        input.open(dataPath);
    }
    if (!input) {
        input.clear();
        dataPath = "../../data/gaming_terms.txt";
        input.open(dataPath);
    }
    if (!input) {
        std::cerr << "Tidak dapat membuka file kamus: data/gaming_terms.txt\n";
        return false;
    }

    std::string line;
    std::size_t lineNumber = 0;
    std::size_t entryCount = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (trim(line).empty())
            continue;

        const std::size_t separator = line.find('|');
        if (separator == std::string::npos) {
            std::cerr << "Format file kamus salah pada baris " << lineNumber << ".\n";
            return false;
        }

        const std::string key = lowercase(trim(line.substr(0, separator)));
        const std::string meaning = trim(line.substr(separator + 1));
        if (key.empty() || meaning.empty()) {
            std::cerr << "Istilah atau arti kosong pada baris " << lineNumber << ".\n";
            return false;
        }

        tree.insert(key, meaning);
        ++entryCount;
    }

    if (input.bad()) {
        std::cerr << "Gagal membaca file kamus: " << dataPath << '\n';
        return false;
    }
    if (entryCount == 0) {
        std::cerr << "File kamus tidak berisi istilah: " << dataPath << '\n';
        return false;
    }
    return true;
}

static bool appendDictionaryEntry(const std::string& dataPath,
                                  const std::string& key,
                                  const std::string& meaning) {
    std::ofstream output(dataPath, std::ios::app);
    if (!output) {
        std::cerr << "Tidak dapat menulis ke file kamus: " << dataPath << '\n';
        return false;
    }

    output << key << '|' << meaning << '\n';
    if (!output) {
        std::cerr << "Gagal menyimpan istilah ke file kamus.\n";
        return false;
    }
    return true;
}

static void clearScreen() {
    std::cout << "\033[2J\033[H";
}

int main() {
    RedBlackTree gaming;
    std::string dictionaryPath = "data/gaming_terms.txt";
    if (!seedDictionary(gaming, dictionaryPath))
        return 1;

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
            else if (key.find('|') != std::string::npos ||
                     meaning.find('|') != std::string::npos)
                std::cout << "\nIstilah dan arti tidak boleh mengandung karakter |.\n";
            else {
                std::string existingMeaning;
                EasterEgg* existingGimmick = nullptr;
                if (gaming.search(key, existingMeaning, existingGimmick)) {
                    std::cout << "\nIstilah sudah ada di kamus.\n";
                } else if (appendDictionaryEntry(dictionaryPath, key, meaning)) {
                    gaming.insert(key, meaning);
                    std::cout << "\nIstilah berhasil ditambahkan dan disimpan.\n";
                }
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