#pragma once
#include <map>
#include <memory>
#include <string>

#include "../datos/RepositorioUsuarios.h"

struct Sesion {
    std::string token;
    std::unique_ptr<Usuario> usuario;
};

// Controlador (GRASP): login, logout y quien es el usuario de cada peticion.
class ControladorSesion {
public:
    explicit ControladorSesion(RepositorioUsuarios& usuarios);

    Sesion iniciar(const std::string& usuario, const std::string& clave);  // lanza NoAutorizado
    std::unique_ptr<Usuario> usuarioDe(const std::string& token);         // nullptr si no hay sesion
    void cerrar(const std::string& token);

private:
    RepositorioUsuarios& usuarios_;
    // shortcut: sesiones en memoria, se pierden al cerrar el programa; pasar a una tabla si hace falta.
    std::map<std::string, int> sesiones_;  // token -> id del usuario
};
