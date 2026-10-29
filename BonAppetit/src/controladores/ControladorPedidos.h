#pragma once
#include <memory>
#include <string>
#include <vector>

#include "../datos/RepositorioLocales.h"
#include "../datos/RepositorioMesas.h"
#include "../datos/RepositorioPedidos.h"
#include "../datos/RepositorioPlatos.h"

// Lo que llega desde la interfaz por cada plato del pedido.
struct LineaPedido {
    int platoId = 0;
    int cantidad = 1;
    std::string nota;
};

// Controlador (GRASP): coordina el registro y seguimiento de pedidos.
// Es quien conoce a todos los involucrados: local, mesa, platos y pedido.
class ControladorPedidos {
public:
    ControladorPedidos(RepositorioLocales& locales, RepositorioMesas& mesas,
                       RepositorioPlatos& platos, RepositorioPedidos& pedidos);

    std::vector<std::unique_ptr<Pedido>> listarPorLocal(int localId);
    std::unique_ptr<Pedido> crear(int localId, int mesaId, const std::string& cliente,
                                  const std::vector<LineaPedido>& lineas);
    std::unique_ptr<Pedido> avanzar(int pedidoId);
    std::unique_ptr<Pedido> cancelar(int pedidoId);

private:
    std::unique_ptr<Pedido> buscar(int pedidoId);
    void liberarMesaSiCorresponde(const Pedido& pedido);

    RepositorioLocales& locales_;
    RepositorioMesas& mesas_;
    RepositorioPlatos& platos_;
    RepositorioPedidos& pedidos_;
};
