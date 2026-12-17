#pragma once
#include <memory>
#include <string>
#include <vector>

#include "../datos/RepositorioModelo.h"
#include "../datos/RepositorioPedidos.h"
#include "../datos/RepositorioPerfiles.h"
#include "../datos/RepositorioPlatos.h"
#include "../datos/RepositorioValoraciones.h"
#include "../servicio/Recomendador.h"

// El resultado guarda el menu completo porque cada Recomendacion apunta a un plato de ese menu.
struct ResultadoRecomendacion {
    std::vector<std::unique_ptr<Plato>> menu;
    std::vector<Recomendacion> recomendaciones;
};

// Controlador (GRASP): arma las preferencias del cliente (perfil + valoraciones) y usa el Recomendador.
class ControladorRecomendador {
public:
    ControladorRecomendador(RepositorioPlatos& platos, RepositorioPedidos& pedidos,
                            RepositorioValoraciones& valoraciones, RepositorioPerfiles& perfiles,
                            RepositorioModelo& modelos);

    // Carpeta con los archivos del modelo BPR. Devuelve false si faltan o estan danados.
    bool cargarBpr(const std::string& carpeta) { return recomendador_.modelo().cargarBpr(carpeta); }

    ResultadoRecomendacion recomendar(const Preferencias& preferencias);

    // Recomienda para un cliente registrado: alergias y preferencias salen de su perfil;
    // los platos que califico <= 2 quedan excluidos.
    ResultadoRecomendacion recomendarPara(int usuarioId, const std::string& categoria);

    // Que entendio el modelo BPR de cada plato de la carta y su vector (para compararlo con Python).
    struct PlatoBpr {
        std::string nombre;
        ModeloBPR::Rasgos rasgos;
        std::vector<double> vector;
    };
    std::vector<PlatoBpr> cartaSegunBpr();

    // Reentrena el modelo con todas las valoraciones y lo guarda en la base de datos.
    ModeloIA::Entrenamiento entrenar();

private:
    RepositorioPlatos& platos_;
    RepositorioPedidos& pedidos_;
    RepositorioValoraciones& valoraciones_;
    RepositorioPerfiles& perfiles_;
    RepositorioModelo& modelos_;
    Recomendador recomendador_;  // se instancia junto con el controlador

    std::vector<Valoracion> todasLasValoraciones();
};
