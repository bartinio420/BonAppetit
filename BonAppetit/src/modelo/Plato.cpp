#include "Plato.h"

#include <stdexcept>

Plato::Plato(const DatosPlato& datos) : datos_(datos) {
    if (datos_.nombre.empty()) throw std::invalid_argument("El plato necesita un nombre");
    if (datos_.precio < 0) throw std::invalid_argument("El precio no puede ser negativo");
    if (datos_.picante < 0 || datos_.picante > 3)
        throw std::invalid_argument("El nivel de picante va de 0 a 3");
}

std::unique_ptr<Plato> FabricaPlatos::crear(const std::string& categoria, const DatosPlato& datos) {
    if (categoria == "Entrada") return std::make_unique<Entrada>(datos);
    if (categoria == "Fondo") return std::make_unique<Fondo>(datos);
    if (categoria == "Postre") return std::make_unique<Postre>(datos);
    if (categoria == "Bebida") return std::make_unique<Bebida>(datos);
    throw std::invalid_argument("Categoría de plato desconocida: " + categoria);
}

const std::vector<std::string>& FabricaPlatos::categorias() {
    static const std::vector<std::string> lista = {"Entrada", "Fondo", "Postre", "Bebida"};
    return lista;
}
