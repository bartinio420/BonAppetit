#include "Pedido.h"

#include <stdexcept>

std::string aTexto(EstadoPedido estado) {
    switch (estado) {
        case EstadoPedido::Pendiente: return "Pendiente";
        case EstadoPedido::EnPreparacion: return "En preparacion";
        case EstadoPedido::Listo: return "Listo";
        case EstadoPedido::Entregado: return "Entregado";
        case EstadoPedido::Pagado: return "Pagado";
        case EstadoPedido::Cancelado: return "Cancelado";
    }
    return "Pendiente";
}

EstadoPedido estadoPedidoDesdeTexto(const std::string& texto) {
    if (texto == "Pendiente") return EstadoPedido::Pendiente;
    if (texto == "En preparacion") return EstadoPedido::EnPreparacion;
    if (texto == "Listo") return EstadoPedido::Listo;
    if (texto == "Entregado") return EstadoPedido::Entregado;
    if (texto == "Pagado") return EstadoPedido::Pagado;
    if (texto == "Cancelado") return EstadoPedido::Cancelado;
    throw std::invalid_argument("Estado de pedido desconocido: " + texto);
}

Pedido::Pedido(int localId, int mesaId, std::string cliente)
    : localId_(localId), mesaId_(mesaId), cliente_(std::move(cliente)) {}

void Pedido::agregarItem(const Plato& plato, int cantidad, const std::string& nota) {
    if (cantidad <= 0) throw std::invalid_argument("La cantidad debe ser mayor que cero");
    if (!plato.estaDisponible())
        throw std::logic_error("El plato \"" + plato.nombre() + "\" no está disponible");

    // Si el plato ya esta en el pedido (y sin nota distinta) solo se suma la cantidad.
    for (auto& item : items_) {
        if (item.platoId == plato.id() && item.nota == nota) {
            item.cantidad += cantidad;
            return;
        }
    }
    ItemPedido item;
    item.platoId = plato.id();
    item.nombrePlato = plato.nombre();
    item.cantidad = cantidad;
    item.precioUnitario = plato.precio();
    item.nota = nota;
    items_.push_back(item);
}

int Pedido::total() const {
    int suma = 0;
    for (const auto& item : items_) suma += item.subtotal();
    return suma;
}

bool Pedido::estaActivo() const {
    return estado_ != EstadoPedido::Pagado && estado_ != EstadoPedido::Cancelado;
}

void Pedido::avanzar() {
    switch (estado_) {
        case EstadoPedido::Pendiente: estado_ = EstadoPedido::EnPreparacion; break;
        case EstadoPedido::EnPreparacion: estado_ = EstadoPedido::Listo; break;
        case EstadoPedido::Listo: estado_ = EstadoPedido::Entregado; break;
        case EstadoPedido::Entregado: estado_ = EstadoPedido::Pagado; break;
        default: throw std::logic_error("El pedido ya está cerrado (" + aTexto(estado_) + ")");
    }
}

void Pedido::cancelar() {
    if (estado_ != EstadoPedido::Pendiente && estado_ != EstadoPedido::EnPreparacion)
        throw std::logic_error("Solo se puede cancelar un pedido pendiente o en preparación");
    estado_ = EstadoPedido::Cancelado;
}

void Pedido::restaurar(EstadoPedido estado, const std::string& creado, int mesaNumero) {
    estado_ = estado;
    creado_ = creado;
    mesaNumero_ = mesaNumero;
}
