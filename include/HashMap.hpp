#pragma once

#include <cstddef>
#include <string>

#include "EasterEgg.hpp"

class CustomHashMap {
private:
    struct Node {
        std::string key;
        std::string translation;
        EasterEgg* gimmick;
        Node* next;
    };

    Node** buckets;
    size_t capacity;
    size_t count;

    static size_t hashKey(const std::string& key) {
        // djb2
        size_t hash = 5381;

        for (unsigned char c : key)
            hash = ((hash << 5) + hash) + c;

        return hash;
    }

    void rehash(size_t newCapacity) {
        Node** newBuckets = new Node*[newCapacity]();

        for (size_t i = 0; i < capacity; ++i) {
            Node* node = buckets[i];

            while (node != nullptr) {
                Node* next = node->next;
                size_t index = hashKey(node->key) % newCapacity;
                node->next = newBuckets[index];
                newBuckets[index] = node;
                node = next;
            }
        }

        delete[] buckets;
        buckets = newBuckets;
        capacity = newCapacity;
    }

    void clear() {
        for (size_t i = 0; i < capacity; ++i) {
            Node* node = buckets[i];

            while (node != nullptr) {
                Node* next = node->next;
                delete node->gimmick;
                delete node;
                node = next;
            }
        }

        count = 0;
    }

public:
    CustomHashMap()
        : buckets(new Node*[16]()), capacity(16), count(0) {}

    ~CustomHashMap() {
        clear();
        delete[] buckets;
    }

    CustomHashMap(const CustomHashMap&) = delete;
    CustomHashMap& operator=(const CustomHashMap&) = delete;

    bool insert(
        const std::string& key,
        const std::string& translation,
        EasterEgg* gimmick = nullptr
    ) {
        size_t index = hashKey(key) % capacity;

        for (Node* node = buckets[index]; node != nullptr; node = node->next) {
            if (node->key == key) {
                node->translation = translation;

                if (node->gimmick != gimmick) {
                    delete node->gimmick;
                    node->gimmick = gimmick;
                }

                return false;
            }
        }

        Node* node = new Node{key, translation, gimmick, buckets[index]};
        buckets[index] = node;
        ++count;

        if (loadFactor() > 0.75)
            rehash(capacity * 2);

        return true;
    }

    bool search(
        const std::string& key,
        std::string& outTranslation,
        EasterEgg*& outGimmick
    ) const {
        size_t index = hashKey(key) % capacity;

        for (Node* node = buckets[index]; node != nullptr; node = node->next) {
            if (node->key == key) {
                outTranslation = node->translation;
                outGimmick = node->gimmick;
                return true;
            }
        }

        return false;
    }

    void forEach(
        void (*callback)(const std::string&, const std::string&)
    ) const {
        for (size_t i = 0; i < capacity; ++i) {
            for (Node* node = buckets[i]; node != nullptr; node = node->next)
                callback(node->key, node->translation);
        }
    }

    size_t size() const { return count; }
    size_t bucketCount() const { return capacity; }

    double loadFactor() const {
        return capacity == 0
            ? 0.0
            : static_cast<double>(count) / static_cast<double>(capacity);
    }

    size_t bucketIndex(const std::string& key) const {
        return hashKey(key) % capacity;
    }

    size_t chainLength(const std::string& key) const {
        size_t index = hashKey(key) % capacity;
        size_t length = 0;

        for (Node* node = buckets[index]; node != nullptr; node = node->next)
            ++length;

        return length;
    }
};
