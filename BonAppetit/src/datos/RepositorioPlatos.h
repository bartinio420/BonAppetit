#pragma once
#include <memory>
#include <vector>

#include "../modelo/Plato.h"

// Lee el menu (con sus alergenos) que guarda PHP. El recomendador no escribe platos.
class RepositorioPlatos {
public:
    std::vector<std::unique_ptr<Plato>> listar();
};
