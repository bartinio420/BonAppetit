#pragma once
#include <string>

// Guarda el modelo de IA entrenado (pesos y vocabulario) como texto JSON en la tabla modelo_ia.
class RepositorioModelo {
public:
    std::string cargar();                      // "" si todavia no se ha entrenado
    void guardar(const std::string& datos);
};
