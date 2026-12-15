#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "EggRegistry.hpp"
#include "HashMap.hpp"
#include "RedBlackTree.hpp"

enum class EngineType {
    RedBlackTree,
    CustomHashMap
};

struct TraceStep {
    std::string key;
    char direction; // '^' root, 'L' left, 'R' right
    bool black;
};

struct InsertStats {
    int rotations = 0;
    int recolors = 0;
    bool rehashed = false;
    size_t oldBuckets = 0;
    size_t newBuckets = 0;
};

struct SearchResult {
    bool found = false;
    std::string translation;

    // Non-owning: instance dimiliki oleh EggRegistry.
    EasterEgg* gimmick = nullptr;

    std::vector<TraceStep> trace;
    int depth = -1;

    size_t bucketIndex = 0;
    size_t chainLength = 0;
    size_t bucketCount = 0;
    double loadFactor = 0.0;

    double elapsedMs = 0.0;
};

class DictionaryEngine {
public:
    DictionaryEngine();

    bool insert(const std::string& key, const std::string& value, bool secret = false);
    void finalize();

    bool contains(const std::string& key) const;
    void snapshot(std::vector<RedBlackTree::NodeView>& out) const;

    const SearchResult& search(const std::string& key);
    const InsertStats& lastInsertStats() const { return insertStats; }
    const SearchResult& lastResult() const { return lastSearchResult; }
    const std::string& lastKey() const { return lastSearchKey; }

    void setEngine(EngineType type) { active = type; }
    EngineType engine() const { return active; }
    const char* engineName() const;
    const char* engineComplexity() const;

    const std::vector<std::string>& keys() const { return allKeys; }
    const std::vector<std::string>& publicKeys() const { return dictionaryKeys; }
    size_t size() const { return dictionaryKeys.size(); }
    size_t secretCount() const { return secretKeys.size(); }

    EggRegistry& eggs() { return eggRegistry; }
    const EggRegistry& eggs() const { return eggRegistry; }

private:
    // Deklarasi paling awal agar dihancurkan paling akhir: registry adalah
    // satu-satunya pemilik EasterEgg*, sementara node tree/hash non-owning.
    EggRegistry eggRegistry;

    RedBlackTree tree;
    CustomHashMap hash;
    std::vector<std::string> dictionaryKeys;
    std::vector<std::string> secretKeys;
    std::vector<std::string> allKeys;
    SearchResult lastSearchResult;
    InsertStats insertStats;
    std::string lastSearchKey;
    EngineType active = EngineType::RedBlackTree;
};
