#pragma once
#include <set>
#include <string>

// Restricciones y gustos del cliente. Vienen de su perfil (alergias, preferencias de comida)
// y de sus valoraciones anteriores (rechazados).
struct Preferencias {
    int usuarioId = 0;          // 0 = anonimo (sin historial)
    bool vegetariano = false;
    bool sinGluten = false;
    int picanteMaximo = 3;      // 0 = nada de picante
    int presupuesto = 0;        // 0 = sin limite
    std::string categoria;      // vacio = cualquiera
    std::set<int> alergias;     // ids de alergenos: un plato que los contenga NUNCA se recomienda
    std::set<int> rechazados;   // ids de platos que el cliente califico mal: NUNCA se recomiendan
};
