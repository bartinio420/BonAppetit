#include "ControladorLocales.h"

#include "Errores.h"

ControladorLocales::ControladorLocales(RepositorioLocales& locales, RepositorioMesas& mesas,
                                       RepositorioPlatos& platos, RepositorioPedidos& pedidos)
    : locales_(locales), mesas_(mesas), platos_(platos), pedidos_(pedidos) {}

std::vector<std::unique_ptr<Establecimiento>> ControladorLocales::listar() { return locales_.listar(); }

std::unique_ptr<Establecimiento> ControladorLocales::buscar(int localId) {
    auto local = locales_.buscar(localId);
    if (!local) throw NoEncontrado("El local no existe");
    return local;
}

Resumen ControladorLocales::resumen(int localId) {
    buscar(localId);  // valida que el local exista

    Resumen r;
    for (const auto& pedido : pedidos_.listarPorLocal(localId))
        if (pedido->estaActivo()) r.pedidosActivos++;

    auto mesas = mesas_.listarPorLocal(localId);
    r.mesasTotal = static_cast<int>(mesas.size());
    for (const auto& mesa : mesas)
        if (mesa->estado() == EstadoMesa::Ocupada) r.mesasOcupadas++;

    for (const auto& plato : platos_.listar())
        if (plato->estaDisponible()) r.platosDisponibles++;

    r.ventasHoy = pedidos_.ventasDeHoy(localId);
    r.masPedidos = pedidos_.masPedidos(localId, 5);
    return r;
}
