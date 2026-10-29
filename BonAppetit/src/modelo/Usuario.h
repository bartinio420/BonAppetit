#pragma once
#include <memory>
#include <stdexcept>
#include <string>

// Clase base abstracta para quien entra al sistema. El rol decide a que pantalla va.
class Usuario {
public:
    Usuario(int id, std::string usuario, std::string nombre)
        : id_(id), usuario_(std::move(usuario)), nombre_(std::move(nombre)) {}
    virtual ~Usuario() = default;

    virtual std::string rol() const = 0;
    virtual std::string paginaInicio() const = 0;  // a donde se redirige despues del login
    virtual bool esPersonal() const = 0;           // el personal puede usar pedidos, mesas y menu

    int id() const { return id_; }
    const std::string& usuario() const { return usuario_; }
    const std::string& nombre() const { return nombre_; }

private:
    int id_;
    std::string usuario_;
    std::string nombre_;
};

class Cliente : public Usuario {
public:
    using Usuario::Usuario;
    std::string rol() const override { return "Cliente"; }
    std::string paginaInicio() const override { return "/cliente.html"; }
    bool esPersonal() const override { return false; }
};

class Personal : public Usuario {
public:
    using Usuario::Usuario;
    std::string rol() const override { return "Personal"; }
    std::string paginaInicio() const override { return "/index.html"; }
    bool esPersonal() const override { return true; }
};

inline std::unique_ptr<Usuario> crearUsuario(const std::string& rol, int id, const std::string& usuario,
                                             const std::string& nombre) {
    if (rol == "Cliente") return std::make_unique<Cliente>(id, usuario, nombre);
    if (rol == "Personal") return std::make_unique<Personal>(id, usuario, nombre);
    throw std::invalid_argument("Rol desconocido: " + rol);
}
