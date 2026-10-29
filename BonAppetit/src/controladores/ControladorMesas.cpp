#include "ControladorMesas.h"

#include "Errores.h"

ControladorMesas::ControladorMesas(RepositorioMesas& mesas, RepositorioPedidos& pedidos)
    : mesas_(mesas), pedidos_(pedidos) {}

std::vector<std::unique_ptr<Mesa>> ControladorMesas::listarPorLocal(int localId) {
    return mesas_.listarPorLocal(localId);
}

std::unique_ptr<Mesa> ControladorMesas::cambiarEstado(int mesaId, const std::string& nuevoEstado) {
    std::unique_ptr<Mesa> mesa = mesas_.buscar(mesaId);
    if (!mesa) throw NoEncontrado("La mesa no existe");

    if (nuevoEstado == "Reservada") {
        mesa->reservar();
    } else if (nuevoEstado == "Libre") {
        if (pedidos_.activosEnMesa(mesa->id()) > 0)
            throw std::logic_error("La mesa tiene pedidos sin pagar, no se puede liberar");
        mesa->liberar();
    } else {
        throw std::invalid_argument("Solo se puede reservar o liberar una mesa a mano");
    }
    mesas_.guardar(*mesa);
    return mesa;
}
