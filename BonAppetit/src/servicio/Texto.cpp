#include "Texto.h"

#include <cctype>

namespace {
// Letra base de una tilde UTF-8 de dos bytes (0xC3 xx): a-e-i-o-u-n en minuscula o mayuscula; 0 si no es una de ellas.
char sinTilde(unsigned char segundo) {
    switch (segundo) {
        case 0xA1: case 0x81: return 'a';
        case 0xA9: case 0x89: return 'e';
        case 0xAD: case 0x8D: return 'i';
        case 0xB3: case 0x93: return 'o';
        case 0xBA: case 0x9A: case 0xBC: case 0x9C: return 'u';
        case 0xB1: case 0x91: return 'n';
        default: return 0;
    }
}
}  // namespace

std::vector<std::string> separarPalabras(const std::string& texto) {
    std::vector<std::string> palabras;
    std::string actual;
    for (size_t i = 0; i < texto.size(); i++) {
        unsigned char c = texto[i];
        char base = 0;
        if (c == 0xC3 && i + 1 < texto.size() && (base = sinTilde(texto[i + 1])) != 0) i++;
        if (base) {
            actual += base;
        } else if (std::isalnum(c)) {
            actual += static_cast<char>(std::tolower(c));
        } else if (!actual.empty()) {
            palabras.push_back(actual);
            actual.clear();
        }
    }
    if (!actual.empty()) palabras.push_back(actual);
    return palabras;
}
