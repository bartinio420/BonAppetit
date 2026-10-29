#pragma once
#include <string>

// Opinion de un cliente sobre un plato: es el dato con el que se entrena el recomendador.
struct Valoracion {
    static constexpr int RECHAZO_MAXIMO = 2;  // calificacion <= 2 significa "no me gusto"

    int id = 0;
    int usuarioId = 0;
    int platoId = 0;
    int calificacion = 0;  // 1 a 5
    std::string comentario;

    bool esRechazo() const { return calificacion <= RECHAZO_MAXIMO; }
};
