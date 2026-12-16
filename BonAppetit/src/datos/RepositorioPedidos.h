#pragma once
#include <map>

// Solo lo que necesita el recomendador de los pedidos (los pedidos los maneja PHP).
class RepositorioPedidos {
public:
    // plato_id -> veces que se ha pedido
    std::map<int, int> vecesPedidoPorPlato();
};
