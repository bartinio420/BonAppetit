#include "RepositorioPlatos.h"

#include <map>
#include <set>

#include "BaseDatos.h"

namespace {
const char* COLUMNAS =
    "id, nombre, descripcion, categoria, precio, vegetariano, sin_gluten, picante, disponible";

std::unique_ptr<Plato> leerFila(const Consulta& c) {
    DatosPlato d;
    d.id = c.entero(0);
    d.nombre = c.texto(1);
    d.descripcion = c.texto(2);
    d.precio = c.entero(4);
    d.vegetariano = c.entero(5) != 0;
    d.sinGluten = c.entero(6) != 0;
    d.picante = c.entero(7);
    d.disponible = c.entero(8) != 0;
    return FabricaPlatos::crear(c.texto(3), d);
}
}  // namespace

std::vector<std::unique_ptr<Plato>> RepositorioPlatos::listar() {
    std::vector<std::unique_ptr<Plato>> platos;
    Consulta c(std::string("SELECT ") + COLUMNAS +
               " FROM platos ORDER BY CASE categoria WHEN 'Entrada' THEN 1 WHEN 'Fondo' THEN 2 "
               "WHEN 'Postre' THEN 3 ELSE 4 END, nombre");
    while (c.siguiente()) platos.push_back(leerFila(c));

    std::map<int, std::set<int>> alergenos;
    Consulta a("SELECT plato_id, alergeno_id FROM plato_alergenos");
    while (a.siguiente()) alergenos[a.entero(0)].insert(a.entero(1));
    for (auto& plato : platos) plato->setAlergenos(alergenos[plato->id()]);
    return platos;
}

std::unique_ptr<Plato> RepositorioPlatos::buscar(int id) {
    Consulta c(std::string("SELECT ") + COLUMNAS + " FROM platos WHERE id = ?");
    c.enlazar(1, id);
    if (!c.siguiente()) return nullptr;
    auto plato = leerFila(c);

    std::set<int> alergenos;
    Consulta a("SELECT alergeno_id FROM plato_alergenos WHERE plato_id = ?");
    a.enlazar(1, id);
    while (a.siguiente()) alergenos.insert(a.entero(0));
    plato->setAlergenos(std::move(alergenos));
    return plato;
}

void RepositorioPlatos::guardar(Plato& plato) {
    const bool esNuevo = plato.id() == 0;
    Consulta c(esNuevo
        ? "INSERT INTO platos (nombre, descripcion, categoria, precio, vegetariano, sin_gluten, "
          "picante, disponible) VALUES (?, ?, ?, ?, ?, ?, ?, ?)"
        : "UPDATE platos SET nombre = ?, descripcion = ?, categoria = ?, precio = ?, "
          "vegetariano = ?, sin_gluten = ?, picante = ?, disponible = ? WHERE id = ?");
    c.enlazar(1, plato.nombre())
        .enlazar(2, plato.descripcion())
        .enlazar(3, plato.categoria())
        .enlazar(4, plato.precio())
        .enlazar(5, plato.esVegetariano() ? 1 : 0)
        .enlazar(6, plato.esSinGluten() ? 1 : 0)
        .enlazar(7, plato.picante())
        .enlazar(8, plato.estaDisponible() ? 1 : 0);
    if (!esNuevo) c.enlazar(9, plato.id());
    c.ejecutar();
    if (esNuevo) plato.setId(BaseDatos::instancia().ultimoId());
}

void RepositorioPlatos::eliminar(int id) {
    Consulta c("DELETE FROM platos WHERE id = ?");
    c.enlazar(1, id).ejecutar();
}
