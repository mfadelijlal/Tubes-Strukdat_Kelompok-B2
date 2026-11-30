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

inline bool showEgg = false;
inline std::string eggType;
inline std::string eggKicker;
inline std::string eggTitle;
inline std::string eggArt;
inline std::string eggMessage;
inline bool eggHasScene = false;

inline double eggOpenedAt = 0.0;
inline bool eggToxicMuted = false;
inline int comboCount = 1;
inline double comboLastAt = 0.0;
inline int lootRoll = 1; // 0 = common, 1 = legendary
