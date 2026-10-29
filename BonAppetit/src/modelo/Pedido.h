#pragma once
#include <string>
#include <vector>

#include "Plato.h"

enum class EstadoPedido { Pendiente, EnPreparacion, Listo, Entregado, Pagado, Cancelado };

std::string aTexto(EstadoPedido estado);
EstadoPedido estadoPedidoDesdeTexto(const std::string& texto);

// Una linea del pedido. Guarda el precio del momento, por si el menu cambia despues.
struct ItemPedido {
    int platoId = 0;
    std::string nombrePlato;
    int cantidad = 1;
    int precioUnitario = 0;
    std::string nota;

    int subtotal() const { return cantidad * precioUnitario; }
};

class Pedido {
public:
    Pedido(int localId, int mesaId, std::string cliente);

    int id() const { return id_; }
    int localId() const { return localId_; }
    int mesaId() const { return mesaId_; }        // 0 = para llevar
    int mesaNumero() const { return mesaNumero_; }
    const std::string& cliente() const { return cliente_; }
    EstadoPedido estado() const { return estado_; }
    const std::string& creado() const { return creado_; }
    const std::vector<ItemPedido>& items() const { return items_; }

    void agregarItem(const Plato& plato, int cantidad, const std::string& nota = "");
    int total() const;
    bool estaActivo() const;

    // Pendiente -> En preparacion -> Listo -> Entregado -> Pagado
    void avanzar();
    void cancelar();

    // Solo los usa el repositorio al reconstruir un pedido desde la BD.
    void setId(int id) { id_ = id; }
    void restaurar(EstadoPedido estado, const std::string& creado, int mesaNumero);
    void restaurarItem(const ItemPedido& item) { items_.push_back(item); }

private:
    int id_ = 0;
    int localId_;
    int mesaId_;
    int mesaNumero_ = 0;
    std::string cliente_;
    EstadoPedido estado_ = EstadoPedido::Pendiente;
    std::string creado_;
    std::vector<ItemPedido> items_;
};
