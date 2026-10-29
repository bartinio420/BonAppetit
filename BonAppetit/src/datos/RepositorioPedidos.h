#pragma once
#include <map>
#include <string>
#include <utility>

#include "../modelo/Pedido.h"
#include "Repositorio.h"

class RepositorioPedidos : public Repositorio<Pedido> {
public:
    std::vector<std::unique_ptr<Pedido>> listar() override;
    std::unique_ptr<Pedido> buscar(int id) override;
    void guardar(Pedido& pedido) override;  // nuevo: inserta pedido + items; existente: actualiza estado
    void eliminar(int id) override;

    std::vector<std::unique_ptr<Pedido>> listarPorLocal(int localId);
    int activosEnMesa(int mesaId);
    int ventasDeHoy(int localId);

    // plato_id -> veces que se ha pedido (lo usa el recomendador)
    std::map<int, int> vecesPedidoPorPlato();
    // los platos mas pedidos de un local: (nombre, cantidad)
    std::vector<std::pair<std::string, int>> masPedidos(int localId, int limite);

private:
    std::vector<std::unique_ptr<Pedido>> consultar(const std::string& filtro, int parametro);
};
