#include "Dictionary.hpp"

#include <fstream>

#include "AppState.hpp"
#include "RedBlackTree.hpp"
#include "TextUtils.hpp"

std::string findDataPath() {
    std::ifstream file("data/gaming_terms.txt");

    if (file.good())
        return "data/gaming_terms.txt";

    file.close();

    file.open("../data/gaming_terms.txt");

    if (file.good())
        return "../data/gaming_terms.txt";

    file.close();

    file.open("../../data/gaming_terms.txt");

    if (file.good())
        return "../../data/gaming_terms.txt";

    return "data/gaming_terms.txt";
}

void loadDictionary(RedBlackTree& tree, const std::string& path) {
    std::ifstream file(path);

    if (!file.is_open()) {
        statusMessage = "Kamus gagal dimuat. Jalankan aplikasi dari folder proyek.";
        return;
    }

    std::string line;

    while (std::getline(file, line)) {
        size_t separator = line.find('|');

        if (separator == std::string::npos)
            continue;

        std::string key = lowercase(trim(line.substr(0, separator)));
        std::string meaning = trim(line.substr(separator + 1));

        if (key.empty() || meaning.empty())
            continue;

        tree.insert(key, meaning);
    }

    file.close();
}
