#include "RepositorioUsuarios.h"

#include "BaseDatos.h"

std::unique_ptr<Usuario> RepositorioUsuarios::buscar(int id) {
    Consulta c("SELECT id, usuario, nombre, rol FROM usuarios WHERE id = ?");
    c.enlazar(1, id);
    if (!c.siguiente()) return nullptr;
    return crearUsuario(c.texto(3), c.entero(0), c.texto(1), c.texto(2));
}

std::unique_ptr<Usuario> RepositorioUsuarios::buscarPorCredenciales(const std::string& usuario,
                                                                   const std::string& clave) {
    // La clave nunca se guarda en texto: se compara SHA-256(sal + clave) dentro de MySQL.
    Consulta c("SELECT id, usuario, nombre, rol FROM usuarios "
               "WHERE usuario = ? AND clave_hash = SHA2(CONCAT(sal, ?), 256)");
    c.enlazar(1, usuario).enlazar(2, clave);
    if (!c.siguiente()) return nullptr;
    return crearUsuario(c.texto(3), c.entero(0), c.texto(1), c.texto(2));
}
