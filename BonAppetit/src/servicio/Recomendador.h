#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "../modelo/Plato.h"
#include "../modelo/Preferencias.h"
#include "../modelo/Valoracion.h"
#include "ModeloIA.h"

struct Recomendacion {
    const Plato* plato = nullptr;
    int puntaje = 0;  // 0 a 100
    std::vector<std::string> motivos;
};

// Recomienda platos del menu. Dos etapas:
//  1) FILTRO DURO (cumple): descarta lo que el cliente no puede o no quiere comer. Nunca lo salta el modelo.
//     Alergias, platos que califico mal, preferencias, disponibilidad, presupuesto y categoria.
//  2) ORDEN: el ModeloIA puntua lo que sobrevivio al filtro.
class Recomendador {
public:
    std::vector<Recomendacion> recomendar(const std::vector<std::unique_ptr<Plato>>& menu,
                                          const Preferencias& preferencias,
                                          const std::map<int, int>& vecesPedido,
                                          const std::vector<Valoracion>& valoraciones,
                                          std::size_t maximo = 6);

    ModeloIA& modelo() { return modelo_; }

private:
    bool cumple(const Plato& plato, const Preferencias& preferencias) const;

    ModeloIA modelo_;
};
