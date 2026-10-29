#pragma once
#include "../modelo/Mesa.h"
#include "Repositorio.h"

class RepositorioMesas : public Repositorio<Mesa> {
public:
    std::vector<std::unique_ptr<Mesa>> listar() override;
    std::unique_ptr<Mesa> buscar(int id) override;
    void guardar(Mesa& mesa) override;
    void eliminar(int id) override;

    std::vector<std::unique_ptr<Mesa>> listarPorLocal(int localId);
};
