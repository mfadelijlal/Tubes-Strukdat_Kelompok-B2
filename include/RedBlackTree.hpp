#pragma once

#include <string>
#include <vector>

#include "EasterEgg.hpp"

class RedBlackTree {
public:
    struct NodeView {
        std::string key;
        bool black;
        int parent;
        int left;
        int right;
        int depth;
    };

private:
    enum class Color { RED, BLACK };

    struct Node {
        std::string key;
        std::string translation;
        EasterEgg* gimmick;
        Color color;
        Node* left;
        Node* right;
        Node* parent;

        Node(const std::string& k, const std::string& t, EasterEgg* e)
            : key(k), translation(t), gimmick(e), color(Color::RED),
              left(nullptr), right(nullptr), parent(nullptr) {}
    };

    Node* root;
    Node* nil;

    int insertRotations = 0;
    int insertRecolors = 0;
    bool trackingInsert = false;

    void leftRotate(Node* x) {
        if (trackingInsert)
            ++insertRotations;

        Node* y = x->right;
        x->right = y->left;
        if (y->left != nil)
            y->left->parent = x;
        y->parent = x->parent;
        if (x->parent == nil)
            root = y;
        else if (x == x->parent->left)
            x->parent->left = y;
        else
            x->parent->right = y;
        y->left = x;
        x->parent = y;
    }

    void rightRotate(Node* y) {
        if (trackingInsert)
            ++insertRotations;

        Node* x = y->left;
        y->left = x->right;
        if (x->right != nil)
            x->right->parent = y;
        x->parent = y->parent;
        if (y->parent == nil)
            root = x;
        else if (y == y->parent->right)
            y->parent->right = x;
        else
            y->parent->left = x;
        x->right = y;
        y->parent = x;
    }

    void insertFixUp(Node* z) {
        while (z->parent->color == Color::RED) {
            if (z->parent == z->parent->parent->left) {
                Node* y = z->parent->parent->right;
                if (y->color == Color::RED) {
                    z->parent->color = Color::BLACK;
                    y->color = Color::BLACK;
                    z->parent->parent->color = Color::RED;
                    if (trackingInsert)
                        ++insertRecolors;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->right) {
                        z = z->parent;
                        leftRotate(z);
                    }
                    z->parent->color = Color::BLACK;
                    z->parent->parent->color = Color::RED;
                    if (trackingInsert)
                        ++insertRecolors;
                    rightRotate(z->parent->parent);
                }
            } else {
                Node* y = z->parent->parent->left;
                if (y->color == Color::RED) {
                    z->parent->color = Color::BLACK;
                    y->color = Color::BLACK;
                    z->parent->parent->color = Color::RED;
                    if (trackingInsert)
                        ++insertRecolors;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->left) {
                        z = z->parent;
                        rightRotate(z);
                    }
                    z->parent->color = Color::BLACK;
                    z->parent->parent->color = Color::RED;
                    if (trackingInsert)
                        ++insertRecolors;
                    leftRotate(z->parent->parent);
                }
            }
        }
        root->color = Color::BLACK;
    }

    void clear(Node* node) {
        if (node == nil)
            return;
        clear(node->left);
        clear(node->right);
        // gimmick adalah pointer non-owning; EggRegistry yang menghapusnya.
        // Node yang sama juga dipakai Hash Map, jadi delete di sini = double free.
        delete node;
    }

    int buildNodeView(Node* node, int depth, std::vector<NodeView>& out) const {
        if (node == nil)
            return -1;

        int index = static_cast<int>(out.size());
        out.push_back({node->key, node->color == Color::BLACK, -1, -1, -1, depth});

        int leftIndex = buildNodeView(node->left, depth + 1, out);
        int rightIndex = buildNodeView(node->right, depth + 1, out);

        out[index].left = leftIndex;
        out[index].right = rightIndex;

        if (leftIndex >= 0)
            out[leftIndex].parent = index;

        if (rightIndex >= 0)
            out[rightIndex].parent = index;

        return index;
    }

    void collect(Node* node, void (*callback)(const std::string&, const std::string&)) const {
        if (node == nil)
            return;
        collect(node->left, callback);
        callback(node->key, node->translation);
        collect(node->right, callback);
    }

    Node* searchNode(const std::string& key) const {
        Node* current = root;
        while (current != nil) {
            if (key == current->key)
                return current;
            current = (key < current->key) ? current->left : current->right;
        }
        return nil;
    }

public:
    struct SearchStep {
        enum class Direction { Root, Left, Right };

        std::string key;
        Direction direction;
        bool black;
    };

    RedBlackTree()
        : root(nullptr), nil(new Node("", "", nullptr)) {
        nil->color = Color::BLACK;
        nil->left = nil;
        nil->right = nil;
        nil->parent = nil;
        root = nil;
    }

    ~RedBlackTree() {
        clear(root);
        delete nil;
    }

    bool insert(const std::string& key, const std::string& translation, EasterEgg* gimmick = nullptr) {
        insertRotations = 0;
        insertRecolors = 0;

        Node* existing = searchNode(key);
        if (existing != nil) {
            existing->translation = translation;
            existing->gimmick = gimmick;
            return false;
        }

        Node* z = new Node(key, translation, gimmick);
        z->left = nil;
        z->right = nil;
        z->parent = nil;

        Node* y = nil;
        Node* x = root;
        while (x != nil) {
            y = x;
            if (z->key < x->key)
                x = x->left;
            else
                x = x->right;
        }
        z->parent = y;
        if (y == nil)
            root = z;
        else if (z->key < y->key)
            y->left = z;
        else
            y->right = z;

        trackingInsert = true;
        insertFixUp(z);
        trackingInsert = false;
        return true;
    }

    bool search(const std::string& key, std::string& outTranslation, EasterEgg*& outGimmick) {
        Node* found = searchNode(key);
        if (found == nil)
            return false;
        outTranslation = found->translation;
        outGimmick = found->gimmick;
        return true;
    }

    bool searchTraced(
        const std::string& key,
        std::string& outTranslation,
        EasterEgg*& outGimmick,
        std::vector<SearchStep>& outTrace,
        int& outDepth
    ) {
        outTrace.clear();
        outDepth = -1;

        Node* current = root;
        Node* parent = nil;

        while (current != nil) {
            SearchStep step;
            step.key = current->key;
            step.black = (current->color == Color::BLACK);

            if (parent == nil)
                step.direction = SearchStep::Direction::Root;
            else if (current == parent->left)
                step.direction = SearchStep::Direction::Left;
            else
                step.direction = SearchStep::Direction::Right;

            outTrace.push_back(step);

            if (key == current->key) {
                outDepth = static_cast<int>(outTrace.size()) - 1;
                outTranslation = current->translation;
                outGimmick = current->gimmick;
                return true;
            }

            parent = current;
            current = (key < current->key) ? current->left : current->right;
        }

        outDepth = static_cast<int>(outTrace.size()) - 1;
        return false;
    }

    void forEach(void (*callback)(const std::string&, const std::string&)) const {
        collect(root, callback);
    }

    void snapshot(std::vector<NodeView>& out) const {
        out.clear();
        buildNodeView(root, 0, out);
    }

    int lastInsertRotations() const { return insertRotations; }
    int lastInsertRecolors() const { return insertRecolors; }

    bool isEmpty() const {
        return root == nil;
    }
};