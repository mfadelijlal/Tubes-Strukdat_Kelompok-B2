#pragma once

#include <string>
#include <vector>

inline std::string statusMessage;

inline bool hasSearched = false;
inline std::string resultTitle;
inline std::string resultIngredients;
inline std::string resultSteps;

inline std::string lastQuery;
inline std::string lastResolvedKey;
inline std::vector<std::string> searchHistory;

inline bool showAbout = false;
inline bool showGlossary = false;
inline bool showPanels = false;

// State UI untuk overlay egg. Metadata dan state per-egg sekarang tinggal
// di class turunan EasterEgg (lihat include/Eggs.hpp).
inline bool showEgg = false;
