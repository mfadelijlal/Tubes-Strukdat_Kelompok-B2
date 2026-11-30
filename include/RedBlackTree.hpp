#pragma once

#include <string>
#include "EasterEgg.hpp"

class RedBlackTree {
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

    void leftRotate(Node* x) {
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
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->right) {
                        z = z->parent;
                        leftRotate(z);
                    }
                    z->parent->color = Color::BLACK;
                    z->parent->parent->color = Color::RED;
                    rightRotate(z->parent->parent);
                }
            } else {
                Node* y = z->parent->parent->left;
                if (y->color == Color::RED) {
                    z->parent->color = Color::BLACK;
                    y->color = Color::BLACK;
                    z->parent->parent->color = Color::RED;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->left) {
                        z = z->parent;
                        rightRotate(z);
                    }
                    z->parent->color = Color::BLACK;
                    z->parent->parent->color = Color::RED;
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
        delete node->gimmick;
        delete node;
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
        Node* existing = searchNode(key);
        if (existing != nil) {
            existing->translation = translation;
            if (existing->gimmick != gimmick) {
                delete existing->gimmick;
                existing->gimmick = gimmick;
            }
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

        insertFixUp(z);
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

    void forEach(void (*callback)(const std::string&, const std::string&)) const {
        collect(root, callback);
    }

    bool isEmpty() const {
        return root == nil;
    }
};