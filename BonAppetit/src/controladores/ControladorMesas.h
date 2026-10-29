#pragma once
#include <memory>
#include <string>
#include <vector>

#include "../datos/RepositorioMesas.h"
#include "../datos/RepositorioPedidos.h"

// Controlador (GRASP): operaciones de la pantalla Mesas.
class ControladorMesas {
public:
    ControladorMesas(RepositorioMesas& mesas, RepositorioPedidos& pedidos);

    std::vector<std::unique_ptr<Mesa>> listarPorLocal(int localId);
    // Cambio manual: solo "Reservada" o "Libre". Ocupar una mesa pasa al crear un pedido.
    std::unique_ptr<Mesa> cambiarEstado(int mesaId, const std::string& nuevoEstado);

private:
    RepositorioMesas& mesas_;
    RepositorioPedidos& pedidos_;
};
