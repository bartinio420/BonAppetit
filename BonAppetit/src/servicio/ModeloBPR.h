#pragma once
#include <map>
#include <set>
#include <string>
#include <vector>

#include "../modelo/Plato.h"

// Modelo BPR entrenado en Python con las calificaciones de Food.com (carpeta ia/). Aqui solo se usa, no se entrena.
// Convierte un plato en un vector: el producto punto entre dos vectores dice cuanto le gusta el segundo plato a quien
// le gusto el primero. Debe dar lo mismo que ia/recomendar.py (se comprueba con ia/comparar_cpp.py).
class ModeloBPR {
public:
    struct Rasgos {
        std::set<std::string> ingredientes, etiquetas;  // en ingles, con los nombres del modelo
    };

    // Lee modelo_bpr.json, W.f32 y diccionario_es.json. Si falta alguno o no cuadra, devuelve false y el modelo queda vacio.
    bool cargar(const std::string& carpeta);
    bool listo() const { return !w_.empty(); }

    // Que reconoce el modelo en el nombre, la descripcion, la categoria y las marcas del plato.
    Rasgos rasgos(const Plato& plato) const;

    // Vector del plato (vacio si el modelo no reconoce nada).
    std::vector<double> vectorDe(const Rasgos& rasgos) const;

    static double producto(const std::vector<double>& a, const std::vector<double>& b);

private:
    struct Columna {
        int fila = 0;       // fila de W
        double peso = 0;    // idf; 0 = ingrediente tan comun que no distingue platos
    };

    void reconocer(const std::string& texto, Rasgos& r) const;

    int k_ = 0;
    double pesoEtiquetas_ = 0;
    std::vector<float> w_;  // matriz por filas: (ingredientes + etiquetas) x k
    std::map<std::string, Columna> ingredientes_, etiquetas_;
    std::map<std::string, Rasgos> diccionario_;  // "poroto negro" -> ingredientes y etiquetas del modelo
    size_t palabrasPorClave_ = 1;                // largo de la frase mas larga del diccionario
};
