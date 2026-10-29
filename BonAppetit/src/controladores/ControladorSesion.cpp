#include "ControladorSesion.h"

#include <random>
#include <stdexcept>

#include "Errores.h"

namespace {
std::string tokenAleatorio() {
    static std::random_device azar;
    const char* hex = "0123456789abcdef";
    std::string token;
    for (int i = 0; i < 32; i++) token += hex[azar() % 16];
    return token;
}
}  // namespace

ControladorSesion::ControladorSesion(RepositorioUsuarios& usuarios) : usuarios_(usuarios) {}

Sesion ControladorSesion::iniciar(const std::string& usuario, const std::string& clave) {
    if (usuario.empty() || clave.empty()) throw std::invalid_argument("Ingresa usuario y contraseña");

    Sesion sesion;
    sesion.usuario = usuarios_.buscarPorCredenciales(usuario, clave);
    if (!sesion.usuario) throw NoAutorizado("Usuario o contraseña incorrectos");

    sesion.token = tokenAleatorio();
    sesiones_[sesion.token] = sesion.usuario->id();
    return sesion;
}

std::unique_ptr<Usuario> ControladorSesion::usuarioDe(const std::string& token) {
    auto encontrada = sesiones_.find(token);
    if (encontrada == sesiones_.end()) return nullptr;
    return usuarios_.buscar(encontrada->second);
}

void ControladorSesion::cerrar(const std::string& token) { sesiones_.erase(token); }
