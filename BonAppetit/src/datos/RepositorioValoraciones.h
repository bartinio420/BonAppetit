#pragma once
#include "../modelo/Valoracion.h"
#include "Repositorio.h"

class RepositorioValoraciones : public Repositorio<Valoracion> {
public:
    std::vector<std::unique_ptr<Valoracion>> listar() override;
    std::unique_ptr<Valoracion> buscar(int id) override;
    void guardar(Valoracion& valoracion) override;  // un cliente tiene una sola valoracion por plato
    void eliminar(int id) override;
};
