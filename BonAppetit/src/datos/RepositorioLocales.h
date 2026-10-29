#pragma once
#include "../modelo/Establecimiento.h"
#include "Repositorio.h"

class RepositorioLocales : public Repositorio<Establecimiento> {
public:
    std::vector<std::unique_ptr<Establecimiento>> listar() override;
    std::unique_ptr<Establecimiento> buscar(int id) override;
    void guardar(Establecimiento& local) override;
    void eliminar(int id) override;
};
