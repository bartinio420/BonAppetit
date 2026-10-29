#pragma once
#include <memory>
#include <string>

#include "../modelo/Usuario.h"

class RepositorioUsuarios {
public:
    std::unique_ptr<Usuario> buscar(int id);  // nullptr si no existe
    // nullptr si el usuario no existe o la clave no coincide
    std::unique_ptr<Usuario> buscarPorCredenciales(const std::string& usuario, const std::string& clave);
};
