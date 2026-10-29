#include "RepositorioMesas.h"

#include "BaseDatos.h"

namespace {
std::unique_ptr<Mesa> leerFila(const Consulta& c) {
    return std::make_unique<Mesa>(c.entero(0), c.entero(1), c.entero(2), c.entero(3),
                                  estadoMesaDesdeTexto(c.texto(4)));
}
}  // namespace

std::vector<std::unique_ptr<Mesa>> RepositorioMesas::listar() {
    std::vector<std::unique_ptr<Mesa>> mesas;
    Consulta c("SELECT id, local_id, numero, capacidad, estado FROM mesas ORDER BY local_id, numero");
    while (c.siguiente()) mesas.push_back(leerFila(c));
    return mesas;
}

std::vector<std::unique_ptr<Mesa>> RepositorioMesas::listarPorLocal(int localId) {
    std::vector<std::unique_ptr<Mesa>> mesas;
    Consulta c("SELECT id, local_id, numero, capacidad, estado FROM mesas "
               "WHERE local_id = ? ORDER BY numero");
    c.enlazar(1, localId);
    while (c.siguiente()) mesas.push_back(leerFila(c));
    return mesas;
}

std::unique_ptr<Mesa> RepositorioMesas::buscar(int id) {
    Consulta c("SELECT id, local_id, numero, capacidad, estado FROM mesas WHERE id = ?");
    c.enlazar(1, id);
    if (!c.siguiente()) return nullptr;
    return leerFila(c);
}

void RepositorioMesas::guardar(Mesa& mesa) {
    const bool esNueva = mesa.id() == 0;
    Consulta c(esNueva
        ? "INSERT INTO mesas (local_id, numero, capacidad, estado) VALUES (?, ?, ?, ?)"
        : "UPDATE mesas SET local_id = ?, numero = ?, capacidad = ?, estado = ? WHERE id = ?");
    c.enlazar(1, mesa.localId())
        .enlazar(2, mesa.numero())
        .enlazar(3, mesa.capacidad())
        .enlazar(4, aTexto(mesa.estado()));
    if (!esNueva) c.enlazar(5, mesa.id());
    c.ejecutar();
    if (esNueva) mesa.setId(BaseDatos::instancia().ultimoId());
}

void RepositorioMesas::eliminar(int id) {
    Consulta c("DELETE FROM mesas WHERE id = ?");
    c.enlazar(1, id).ejecutar();
}
