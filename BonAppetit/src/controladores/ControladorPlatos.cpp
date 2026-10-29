#include "ControladorPlatos.h"

#include "Errores.h"

ControladorPlatos::ControladorPlatos(RepositorioPlatos& platos) : platos_(platos) {}

std::vector<std::unique_ptr<Plato>> ControladorPlatos::listar() { return platos_.listar(); }

std::unique_ptr<Plato> ControladorPlatos::crear(const std::string& categoria, const DatosPlato& datos) {
    // Se instancia la subclase que corresponde (Entrada, Fondo, Postre o Bebida).
    std::unique_ptr<Plato> plato = FabricaPlatos::crear(categoria, datos);
    plato->setId(0);  // es nuevo: el id lo pone la base de datos
    platos_.guardar(*plato);
    return plato;
}

std::unique_ptr<Plato> ControladorPlatos::actualizar(int id, const std::string& categoria, DatosPlato datos) {
    if (!platos_.buscar(id)) throw NoEncontrado("El plato no existe");
    datos.id = id;
    std::unique_ptr<Plato> plato = FabricaPlatos::crear(categoria, datos);
    platos_.guardar(*plato);
    return plato;
}

void ControladorPlatos::eliminar(int id) {
    if (!platos_.buscar(id)) throw NoEncontrado("El plato no existe");
    try {
        platos_.eliminar(id);
    } catch (const std::runtime_error&) {
        // La clave foranea de pedido_items no deja borrar platos con historial.
        throw std::logic_error("Este plato ya aparece en pedidos, así que no se puede eliminar. "
                               "Puedes marcarlo como no disponible.");
    }
}
