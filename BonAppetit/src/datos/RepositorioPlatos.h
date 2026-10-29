#pragma once
#include "../modelo/Plato.h"
#include "Repositorio.h"

class RepositorioPlatos : public Repositorio<Plato> {
public:
    std::vector<std::unique_ptr<Plato>> listar() override;
    std::unique_ptr<Plato> buscar(int id) override;
    void guardar(Plato& plato) override;
    void eliminar(int id) override;
};
