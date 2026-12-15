#include "Engine.hpp"

#include <algorithm>
#include <chrono>

#include "EggEvents.hpp"

DictionaryEngine::DictionaryEngine() {
    registerAllEggs(eggRegistry);
}

bool DictionaryEngine::insert(const std::string& key, const std::string& value, bool secret) {
    size_t bucketsBefore = hash.bucketCount();

    EasterEgg* gimmick = secret ? eggRegistry.find(key) : nullptr;

    bool inserted = tree.insert(key, value, gimmick);
    hash.insert(key, value, gimmick);

    if (inserted) {
        allKeys.push_back(key);

        if (secret)
            secretKeys.push_back(key);
        else
            dictionaryKeys.push_back(key);
    }

    insertStats.rotations = tree.lastInsertRotations();
    insertStats.recolors = tree.lastInsertRecolors();
    insertStats.oldBuckets = bucketsBefore;
    insertStats.newBuckets = hash.bucketCount();
    insertStats.rehashed = insertStats.oldBuckets != insertStats.newBuckets;

    return inserted;
}

bool DictionaryEngine::contains(const std::string& key) const {
    return std::find(allKeys.begin(), allKeys.end(), key) != allKeys.end();
}

void DictionaryEngine::snapshot(std::vector<RedBlackTree::NodeView>& out) const {
    tree.snapshot(out);
}

void DictionaryEngine::finalize() {
    auto normalize = [](std::vector<std::string>& keys) {
        std::sort(keys.begin(), keys.end());
        keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
    };

    normalize(dictionaryKeys);
    normalize(secretKeys);
    normalize(allKeys);
}

const SearchResult& DictionaryEngine::search(const std::string& key) {
    lastSearchResult = SearchResult{};
    lastSearchKey = key;

    auto start = std::chrono::steady_clock::now();

    if (active == EngineType::RedBlackTree) {
        EasterEgg* gimmick = nullptr;
        std::vector<RedBlackTree::SearchStep> steps;
        int depth = -1;

        lastSearchResult.found = tree.searchTraced(
            key, lastSearchResult.translation, gimmick, steps, depth);
        lastSearchResult.depth = depth;
        lastSearchResult.gimmick = gimmick;

        for (const RedBlackTree::SearchStep& step : steps) {
            char direction = '^';

            if (step.direction == RedBlackTree::SearchStep::Direction::Left)
                direction = 'L';
            else if (step.direction == RedBlackTree::SearchStep::Direction::Right)
                direction = 'R';

            lastSearchResult.trace.push_back({step.key, direction, step.black});
        }
    }
    else {
        EasterEgg* gimmick = nullptr;

        lastSearchResult.found = hash.search(key, lastSearchResult.translation, gimmick);
        lastSearchResult.gimmick = gimmick;
        lastSearchResult.bucketIndex = hash.bucketIndex(key);
        lastSearchResult.chainLength = hash.chainLength(key);
        lastSearchResult.bucketCount = hash.bucketCount();
        lastSearchResult.loadFactor = hash.loadFactor();
    }

    auto end = std::chrono::steady_clock::now();
    lastSearchResult.elapsedMs = std::chrono::duration<double, std::milli>(end - start).count();

    return lastSearchResult;
}

const char* DictionaryEngine::engineName() const {
    return active == EngineType::RedBlackTree
        ? "Red-Black Tree (Self-Balancing BST)"
        : "Custom Hash Map (Separate Chaining)";
}

const char* DictionaryEngine::engineComplexity() const {
    return active == EngineType::RedBlackTree ? "O(log n)" : "O(1) average";
}
