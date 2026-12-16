#pragma once
#include <memory>
#include <vector>

#include "../modelo/Valoracion.h"

// Lee las valoraciones que guarda PHP (calificar.html); con ellas se entrena el modelo.
class RepositorioValoraciones {
public:
    std::vector<std::unique_ptr<Valoracion>> listar();
};
