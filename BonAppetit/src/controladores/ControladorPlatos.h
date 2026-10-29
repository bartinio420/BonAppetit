#pragma once
#include <memory>
#include <string>
#include <vector>

#include "../datos/RepositorioPlatos.h"

// Controlador (GRASP): recibe las operaciones del Menu y crea los objetos Plato.
class ControladorPlatos {
public:
    explicit ControladorPlatos(RepositorioPlatos& platos);

    std::vector<std::unique_ptr<Plato>> listar();
    std::unique_ptr<Plato> crear(const std::string& categoria, const DatosPlato& datos);
    std::unique_ptr<Plato> actualizar(int id, const std::string& categoria, DatosPlato datos);
    void eliminar(int id);

private:
    RepositorioPlatos& platos_;
};
