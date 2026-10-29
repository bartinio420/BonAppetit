#pragma once
#include "../modelo/Preferencias.h"

// Lee el perfil del cliente (alergias y preferencias de comida) que guardan los formularios.
class RepositorioPerfiles {
public:
    Preferencias cargar(int usuarioId);  // sin perfil guardado devuelve preferencias vacias
};
