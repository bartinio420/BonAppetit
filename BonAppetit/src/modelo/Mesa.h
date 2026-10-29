#pragma once
#include <string>

enum class EstadoMesa { Libre, Ocupada, Reservada };

std::string aTexto(EstadoMesa estado);
EstadoMesa estadoMesaDesdeTexto(const std::string& texto);

class Mesa {
public:
    Mesa(int id, int localId, int numero, int capacidad, EstadoMesa estado)
        : id_(id), localId_(localId), numero_(numero), capacidad_(capacidad), estado_(estado) {}

    int id() const { return id_; }
    int localId() const { return localId_; }
    int numero() const { return numero_; }
    int capacidad() const { return capacidad_; }
    EstadoMesa estado() const { return estado_; }
    void setId(int id) { id_ = id; }

    // Las reglas de cambio de estado viven aca, no en la interfaz.
    void ocupar();    // Libre o Reservada -> Ocupada
    void reservar();  // Libre -> Reservada
    void liberar();   // cualquiera -> Libre

private:
    int id_;
    int localId_;
    int numero_;
    int capacidad_;
    EstadoMesa estado_;
};
