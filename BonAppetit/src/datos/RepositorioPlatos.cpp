#include "RepositorioPlatos.h"

#include <map>
#include <set>

#include "BaseDatos.h"

namespace {
const char* COLUMNAS =
    "id, nombre, descripcion, categoria, precio, vegetariano, sin_gluten, picante, disponible, "
    "COALESCE(validado_por, 0), COALESCE((SELECT nombre FROM usuarios WHERE id = validado_por), ''), "
    "COALESCE(DATE_FORMAT(validado_en, '%d/%m/%Y %H:%i'), '')";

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
    d.validadoPor = c.entero(9);
    d.validadoPorNombre = c.texto(10);
    d.validadoEn = c.texto(11);
    return FabricaPlatos::crear(c.texto(3), d);
}

// Reparte las filas de plato_alergenos (plato_id, alergeno_id) entre los platos.
void ponerAlergenos(Consulta& a, std::map<int, Plato*>& porId) {
    std::map<int, std::set<int>> alergenos;
    while (a.siguiente()) alergenos[a.entero(0)].insert(a.entero(1));
    for (auto& par : porId) par.second->setAlergenos(alergenos[par.first]);
}
}  // namespace

std::vector<std::unique_ptr<Plato>> RepositorioPlatos::listar() {
    std::vector<std::unique_ptr<Plato>> platos;
    Consulta c(std::string("SELECT ") + COLUMNAS +
               " FROM platos ORDER BY CASE categoria WHEN 'Entrada' THEN 1 WHEN 'Fondo' THEN 2 "
               "WHEN 'Postre' THEN 3 ELSE 4 END, nombre");
    while (c.siguiente()) platos.push_back(leerFila(c));

    std::map<int, Plato*> porId;
    for (auto& plato : platos) porId[plato->id()] = plato.get();
    Consulta a("SELECT plato_id, alergeno_id FROM plato_alergenos");
    ponerAlergenos(a, porId);
    return platos;
}
