#include "ControladorPedidos.h"

#include "Errores.h"

ControladorPedidos::ControladorPedidos(RepositorioLocales& locales, RepositorioMesas& mesas,
                                       RepositorioPlatos& platos, RepositorioPedidos& pedidos)
    : locales_(locales), mesas_(mesas), platos_(platos), pedidos_(pedidos) {}

std::vector<std::unique_ptr<Pedido>> ControladorPedidos::listarPorLocal(int localId) {
    return pedidos_.listarPorLocal(localId);
}

std::unique_ptr<Pedido> ControladorPedidos::buscar(int pedidoId) {
    std::unique_ptr<Pedido> pedido = pedidos_.buscar(pedidoId);
    if (!pedido) throw NoEncontrado("El pedido no existe");
    return pedido;
}

std::unique_ptr<Pedido> ControladorPedidos::crear(int localId, int mesaId, const std::string& cliente,
                                                  const std::vector<LineaPedido>& lineas) {
    std::unique_ptr<Establecimiento> local = locales_.buscar(localId);
    if (!local) throw NoEncontrado("El local no existe");

    // En un food truck no hay mesas: el pedido siempre es para llevar (polimorfismo).
    if (!local->usaMesas()) mesaId = 0;

    std::unique_ptr<Mesa> mesa;
    if (mesaId != 0) {
        mesa = mesas_.buscar(mesaId);
        if (!mesa || mesa->localId() != local->id()) throw NoEncontrado("La mesa no existe");
        mesa->ocupar();  // lanza error si ya esta ocupada
    }

    // Instancia del pedido: el constructor recibe local, mesa y cliente.
    Pedido pedido(local->id(), mesaId, cliente);
    for (const LineaPedido& linea : lineas) {
        std::unique_ptr<Plato> plato = platos_.buscar(linea.platoId);
        if (!plato) throw NoEncontrado("Uno de los platos ya no existe");
        pedido.agregarItem(*plato, linea.cantidad, linea.nota);
    }
    if (pedido.items().empty()) throw std::invalid_argument("El pedido no tiene platos");

    pedidos_.guardar(pedido);
    if (mesa) mesas_.guardar(*mesa);
    return buscar(pedido.id());  // se relee para traer la fecha y el numero de mesa
}

std::unique_ptr<Pedido> ControladorPedidos::avanzar(int pedidoId) {
    std::unique_ptr<Pedido> pedido = buscar(pedidoId);
    pedido->avanzar();
    pedidos_.guardar(*pedido);
    liberarMesaSiCorresponde(*pedido);
    return pedido;
}

std::unique_ptr<Pedido> ControladorPedidos::cancelar(int pedidoId) {
    std::unique_ptr<Pedido> pedido = buscar(pedidoId);
    pedido->cancelar();
    pedidos_.guardar(*pedido);
    liberarMesaSiCorresponde(*pedido);
    return pedido;
}

// Al pagar o cancelar, la mesa queda libre si no le quedan otros pedidos abiertos.
void ControladorPedidos::liberarMesaSiCorresponde(const Pedido& pedido) {
    if (pedido.mesaId() == 0 || pedido.estaActivo()) return;
    if (pedidos_.activosEnMesa(pedido.mesaId()) > 0) return;
    std::unique_ptr<Mesa> mesa = mesas_.buscar(pedido.mesaId());
    if (!mesa) return;
    mesa->liberar();
    mesas_.guardar(*mesa);
}
