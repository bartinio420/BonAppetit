#include "RepositorioModelo.h"

#include "BaseDatos.h"

std::string RepositorioModelo::cargar() {
    Consulta c("SELECT datos FROM modelo_ia WHERE id = 1");
    return c.siguiente() ? c.texto(0) : "";
}

void RepositorioModelo::guardar(const std::string& datos) {
    Consulta c("INSERT INTO modelo_ia (id, datos) VALUES (1, ?) "
               "ON DUPLICATE KEY UPDATE datos = VALUES(datos), entrenado = CURRENT_TIMESTAMP");
    c.enlazar(1, datos).ejecutar();
}
