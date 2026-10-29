#pragma once
#include <stdexcept>

// Se lanza cuando se pide algo que no existe (la API responde 404).
struct NoEncontrado : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Sin sesion o con usuario/clave incorrectos (la API responde 401).
struct NoAutorizado : std::runtime_error {
    using std::runtime_error::runtime_error;
};
