#pragma once

class EggRegistry;

// Mendaftarkan seluruh frasa rahasia ke registry.
// Dipanggil sekali oleh constructor DictionaryEngine.
void registerAllEggs(EggRegistry& registry);
