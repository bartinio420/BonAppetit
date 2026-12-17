#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "../modelo/Plato.h"
#include "../modelo/Valoracion.h"
#include "ModeloBPR.h"

// Modelo de recomendacion entrenable (regresion lineal sobre 4 senales, sin librerias externas).
// Predice cuanto le va a gustar un plato a un cliente, de 0 a 1, usando:
//   popularidad : cuanto se pide el plato
//   calidad     : calificacion promedio que le dan los clientes
//   afinidad    : lo que el ModeloBPR espera que le guste segun los platos que ESE cliente califico bien o mal
//   sentimiento : tono de los comentarios (vocabulario que el modelo aprende de los comentarios + notas)
// Al entrenar, ajusta los pesos de las senales y el vocabulario con las valoraciones guardadas.
// OJO: el modelo solo ORDENA. Alergias, preferencias y rechazos los filtra el Recomendador antes.
class ModeloIA {
public:
    struct Pesos {
        double sesgo = 0.0;
        double popularidad = 0.2;
        double calidad = 0.3;
        double afinidad = 0.4;
        double sentimiento = 0.1;
    };
    struct Senales {
        double popularidad = 0, calidad = 0.5, afinidad = 0.5, sentimiento = 0.5;
    };
    struct Entrenamiento {
        int ejemplos = 0;
        double errorAntes = 0;    // error cuadratico medio, en la escala 0-1
        double errorDespues = 0;
        bool entrenado = false;   // false si hay muy pocas valoraciones
    };

    static constexpr int MINIMO_EJEMPLOS = 5;
    // Con el BPR cargado la afinidad nunca pesa menos que esto: aprendio de 1,1 millones de notas de Food.com y las
    // pocas valoraciones propias no alcanzan para descartarlo (el entrenamiento llegaba a dejarla en 0).
    static constexpr double AFINIDAD_MINIMA = 0.3;

    // Carga el modelo BPR entrenado en ia/. Sin el, la afinidad usa el parecido simple (categoria, marcas y precio).
    bool cargarBpr(const std::string& carpeta) { return bpr_.cargar(carpeta); }
    const ModeloBPR& bpr() const { return bpr_; }

    // Calcula las estadisticas del menu y las valoraciones. Hay que llamarlo antes de senales()/puntuar().
    // El menu debe seguir vivo mientras se use el modelo.
    void preparar(const std::vector<std::unique_ptr<Plato>>& menu, const std::vector<Valoracion>& valoraciones,
                  const std::map<int, int>& vecesPedido);

    Senales senales(int usuarioId, const Plato& plato) const;
    double puntuar(const Senales& s) const;

    Entrenamiento entrenar();  // despues de preparar()

    std::string aJson() const;
    void desdeJson(const std::string& json);  // texto vacio = deja los valores iniciales

    const Pesos& pesos() const { return pesos_; }

private:
    Senales senales(int usuarioId, const Plato& plato, int ignorarValoracion) const;
    double calidad(int platoId, int ignorarValoracion) const;
    double sentimientoPlato(int platoId, int ignorarValoracion) const;
    double sentimientoTexto(const std::string& texto, bool& hayPalabras) const;
    double afinidadBpr(int usuarioId, const Plato& plato) const;
    double parecido(const Plato& a, const Plato& b) const;
    void aprenderVocabulario();
    void asegurarAfinidad();
    double errorMedio(const std::vector<std::pair<Senales, double>>& ejemplos) const;

    Pesos pesos_;
    std::map<std::string, double> palabras_;  // palabra -> polaridad de -1 a 1

    ModeloBPR bpr_;
    std::map<int, std::vector<double>> vectores_;  // plato -> vector BPR (solo los que el modelo reconoce)

    std::map<int, const Plato*> platos_;
    std::vector<Valoracion> valoraciones_;
    std::map<int, std::vector<int>> porPlato_;    // plato -> indices en valoraciones_
    std::map<int, std::vector<int>> porUsuario_;  // usuario -> indices en valoraciones_
    std::map<int, int> vecesPedido_;
    int masPedido_ = 0;
    int precioMaximo_ = 1;
};
