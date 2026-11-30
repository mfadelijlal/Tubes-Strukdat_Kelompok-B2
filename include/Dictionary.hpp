#pragma once

#include <string>

class RedBlackTree;

std::string findDataPath();

void loadDictionary(RedBlackTree& tree, const std::string& path);
