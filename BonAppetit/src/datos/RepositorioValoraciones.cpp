#include "RepositorioValoraciones.h"

#include "BaseDatos.h"

namespace {
const char* COLUMNAS = "id, usuario_id, plato_id, calificacion, comentario";

std::unique_ptr<Valoracion> leerFila(const Consulta& c) {
    auto v = std::make_unique<Valoracion>();
    v->id = c.entero(0);
    v->usuarioId = c.entero(1);
    v->platoId = c.entero(2);
    v->calificacion = c.entero(3);
    v->comentario = c.texto(4);
    return v;
}
}  // namespace

std::vector<std::unique_ptr<Valoracion>> RepositorioValoraciones::listar() {
    std::vector<std::unique_ptr<Valoracion>> lista;
    Consulta c(std::string("SELECT ") + COLUMNAS + " FROM valoraciones");
    while (c.siguiente()) lista.push_back(leerFila(c));
    return lista;
}
