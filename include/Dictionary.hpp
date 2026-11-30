#pragma once

#include <string>

class DictionaryEngine;

std::string findDataPath();

void loadDictionary(DictionaryEngine& engine, const std::string& path);

bool appendEntry(
    const std::string& path,
    const std::string& key,
    const std::string& meaning
);
