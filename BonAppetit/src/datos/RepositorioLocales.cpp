#include "RepositorioLocales.h"

#include "BaseDatos.h"

std::vector<std::unique_ptr<Establecimiento>> RepositorioLocales::listar() {
    std::vector<std::unique_ptr<Establecimiento>> locales;
    Consulta c("SELECT id, nombre, tipo, direccion FROM locales ORDER BY id");
    while (c.siguiente())
        locales.push_back(crearEstablecimiento(c.texto(2), c.entero(0), c.texto(1), c.texto(3)));
    return locales;
}

std::unique_ptr<Establecimiento> RepositorioLocales::buscar(int id) {
    Consulta c("SELECT id, nombre, tipo, direccion FROM locales WHERE id = ?");
    c.enlazar(1, id);
    if (!c.siguiente()) return nullptr;
    return crearEstablecimiento(c.texto(2), c.entero(0), c.texto(1), c.texto(3));
}

void RepositorioLocales::guardar(Establecimiento& local) {
    const bool esNuevo = local.id() == 0;
    Consulta c(esNuevo ? "INSERT INTO locales (nombre, tipo, direccion) VALUES (?, ?, ?)"
                       : "UPDATE locales SET nombre = ?, tipo = ?, direccion = ? WHERE id = ?");
    c.enlazar(1, local.nombre()).enlazar(2, local.tipo()).enlazar(3, local.direccion());
    if (!esNuevo) c.enlazar(4, local.id());
    c.ejecutar();
    if (esNuevo) local.setId(BaseDatos::instancia().ultimoId());
}

void RepositorioLocales::eliminar(int id) {
    Consulta c("DELETE FROM locales WHERE id = ?");
    c.enlazar(1, id).ejecutar();
}
