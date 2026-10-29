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

std::unique_ptr<Valoracion> RepositorioValoraciones::buscar(int id) {
    Consulta c(std::string("SELECT ") + COLUMNAS + " FROM valoraciones WHERE id = ?");
    c.enlazar(1, id);
    if (!c.siguiente()) return nullptr;
    return leerFila(c);
}

void RepositorioValoraciones::guardar(Valoracion& v) {
    Consulta c("INSERT INTO valoraciones (usuario_id, plato_id, calificacion, comentario) "
               "VALUES (?, ?, ?, ?) ON DUPLICATE KEY UPDATE calificacion = VALUES(calificacion), "
               "comentario = VALUES(comentario), creado = CURRENT_TIMESTAMP");
    c.enlazar(1, v.usuarioId).enlazar(2, v.platoId).enlazar(3, v.calificacion).enlazar(4, v.comentario);
    c.ejecutar();
}

void RepositorioValoraciones::eliminar(int id) {
    Consulta c("DELETE FROM valoraciones WHERE id = ?");
    c.enlazar(1, id).ejecutar();
}
