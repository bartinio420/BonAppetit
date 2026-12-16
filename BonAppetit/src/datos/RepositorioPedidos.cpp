#include "RepositorioPedidos.h"

#include "BaseDatos.h"

std::map<int, int> RepositorioPedidos::vecesPedidoPorPlato() {
    std::map<int, int> veces;
    Consulta c("SELECT i.plato_id, SUM(i.cantidad) FROM pedido_items i "
               "JOIN pedidos p ON p.id = i.pedido_id WHERE p.estado != 'Cancelado' "
               "GROUP BY i.plato_id");
    while (c.siguiente()) veces[c.entero(0)] = c.entero(1);
    return veces;
}
