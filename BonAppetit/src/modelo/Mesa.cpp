#include "Mesa.h"

#include <stdexcept>

std::string aTexto(EstadoMesa estado) {
    switch (estado) {
        case EstadoMesa::Libre: return "Libre";
        case EstadoMesa::Ocupada: return "Ocupada";
        case EstadoMesa::Reservada: return "Reservada";
    }
    return "Libre";
}

EstadoMesa estadoMesaDesdeTexto(const std::string& texto) {
    if (texto == "Libre") return EstadoMesa::Libre;
    if (texto == "Ocupada") return EstadoMesa::Ocupada;
    if (texto == "Reservada") return EstadoMesa::Reservada;
    throw std::invalid_argument("Estado de mesa desconocido: " + texto);
}

void Mesa::ocupar() {
    if (estado_ == EstadoMesa::Ocupada)
        throw std::logic_error("La mesa " + std::to_string(numero_) + " ya está ocupada");
    estado_ = EstadoMesa::Ocupada;
}

void Mesa::reservar() {
    if (estado_ != EstadoMesa::Libre)
        throw std::logic_error("Solo se puede reservar una mesa libre");
    estado_ = EstadoMesa::Reservada;
}

void Mesa::liberar() { estado_ = EstadoMesa::Libre; }
