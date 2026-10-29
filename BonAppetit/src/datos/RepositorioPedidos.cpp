#include "RepositorioPedidos.h"

#include "BaseDatos.h"

std::vector<std::unique_ptr<Pedido>> RepositorioPedidos::consultar(const std::string& filtro,
                                                                    int parametro) {
    std::vector<std::unique_ptr<Pedido>> pedidos;
    Consulta c("SELECT p.id, p.local_id, IFNULL(p.mesa_id, 0), p.cliente, p.estado, p.creado, "
               "IFNULL(m.numero, 0) FROM pedidos p LEFT JOIN mesas m ON m.id = p.mesa_id " +
               filtro + " ORDER BY p.id DESC");
    if (!filtro.empty()) c.enlazar(1, parametro);

    while (c.siguiente()) {
        auto pedido = std::make_unique<Pedido>(c.entero(1), c.entero(2), c.texto(3));
        pedido->setId(c.entero(0));
        pedido->restaurar(estadoPedidoDesdeTexto(c.texto(4)), c.texto(5), c.entero(6));

        Consulta items("SELECT i.plato_id, pl.nombre, i.cantidad, i.precio_unitario, i.nota "
                       "FROM pedido_items i JOIN platos pl ON pl.id = i.plato_id "
                       "WHERE i.pedido_id = ? ORDER BY i.id");
        items.enlazar(1, pedido->id());
        while (items.siguiente()) {
            ItemPedido item;
            item.platoId = items.entero(0);
            item.nombrePlato = items.texto(1);
            item.cantidad = items.entero(2);
            item.precioUnitario = items.entero(3);
            item.nota = items.texto(4);
            pedido->restaurarItem(item);
        }
        pedidos.push_back(std::move(pedido));
    }
    return pedidos;
}

std::vector<std::unique_ptr<Pedido>> RepositorioPedidos::listar() { return consultar("", 0); }

std::vector<std::unique_ptr<Pedido>> RepositorioPedidos::listarPorLocal(int localId) {
    return consultar("WHERE p.local_id = ?", localId);
}

std::unique_ptr<Pedido> RepositorioPedidos::buscar(int id) {
    auto encontrados = consultar("WHERE p.id = ?", id);
    if (encontrados.empty()) return nullptr;
    return std::move(encontrados.front());
}

void RepositorioPedidos::guardar(Pedido& pedido) {
    BaseDatos& bd = BaseDatos::instancia();

    if (pedido.id() != 0) {
        Consulta c("UPDATE pedidos SET estado = ? WHERE id = ?");
        c.enlazar(1, aTexto(pedido.estado())).enlazar(2, pedido.id()).ejecutar();
        return;
    }

    // Pedido nuevo: la cabecera y sus items se guardan juntos o no se guarda nada.
    bd.ejecutar("BEGIN");
    try {
        Consulta c("INSERT INTO pedidos (local_id, mesa_id, cliente, estado) VALUES (?, ?, ?, ?)");
        c.enlazar(1, pedido.localId());
        if (pedido.mesaId() == 0) c.enlazarNulo(2);
        else c.enlazar(2, pedido.mesaId());
        c.enlazar(3, pedido.cliente()).enlazar(4, aTexto(pedido.estado())).ejecutar();
        pedido.setId(bd.ultimoId());

        for (const auto& item : pedido.items()) {
            Consulta i("INSERT INTO pedido_items (pedido_id, plato_id, cantidad, precio_unitario, nota) "
                       "VALUES (?, ?, ?, ?, ?)");
            i.enlazar(1, pedido.id())
                .enlazar(2, item.platoId)
                .enlazar(3, item.cantidad)
                .enlazar(4, item.precioUnitario)
                .enlazar(5, item.nota)
                .ejecutar();
        }
        bd.ejecutar("COMMIT");
    } catch (...) {
        bd.ejecutar("ROLLBACK");
        pedido.setId(0);
        throw;
    }
}

void RepositorioPedidos::eliminar(int id) {
    Consulta c("DELETE FROM pedidos WHERE id = ?");
    c.enlazar(1, id).ejecutar();
}

int RepositorioPedidos::activosEnMesa(int mesaId) {
    Consulta c("SELECT COUNT(*) FROM pedidos WHERE mesa_id = ? "
               "AND estado NOT IN ('Pagado', 'Cancelado')");
    c.enlazar(1, mesaId).siguiente();
    return c.entero(0);
}

int RepositorioPedidos::ventasDeHoy(int localId) {
    Consulta c("SELECT IFNULL(SUM(i.cantidad * i.precio_unitario), 0) FROM pedidos p "
               "JOIN pedido_items i ON i.pedido_id = p.id "
               "WHERE p.local_id = ? AND p.estado = 'Pagado' "
               "AND DATE(p.creado) = CURDATE()");
    c.enlazar(1, localId).siguiente();
    return c.entero(0);
}

std::map<int, int> RepositorioPedidos::vecesPedidoPorPlato() {
    std::map<int, int> veces;
    Consulta c("SELECT i.plato_id, SUM(i.cantidad) FROM pedido_items i "
               "JOIN pedidos p ON p.id = i.pedido_id WHERE p.estado != 'Cancelado' "
               "GROUP BY i.plato_id");
    while (c.siguiente()) veces[c.entero(0)] = c.entero(1);
    return veces;
}

std::vector<std::pair<std::string, int>> RepositorioPedidos::masPedidos(int localId, int limite) {
    std::vector<std::pair<std::string, int>> resultado;
    Consulta c("SELECT pl.nombre, SUM(i.cantidad) AS veces FROM pedido_items i "
               "JOIN pedidos p ON p.id = i.pedido_id JOIN platos pl ON pl.id = i.plato_id "
               "WHERE p.local_id = ? AND p.estado != 'Cancelado' "
               "GROUP BY pl.id ORDER BY veces DESC, pl.nombre LIMIT ?");
    c.enlazar(1, localId).enlazar(2, limite);
    while (c.siguiente()) resultado.emplace_back(c.texto(0), c.entero(1));
    return resultado;
}
