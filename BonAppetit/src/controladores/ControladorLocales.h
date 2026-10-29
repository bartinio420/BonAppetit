#pragma once
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "../datos/RepositorioLocales.h"
#include "../datos/RepositorioMesas.h"
#include "../datos/RepositorioPedidos.h"
#include "../datos/RepositorioPlatos.h"

// Numeros que muestra la pantalla de Inicio.
struct Resumen {
    int pedidosActivos = 0;
    int mesasOcupadas = 0;
    int mesasTotal = 0;
    int ventasHoy = 0;
    int platosDisponibles = 0;
    std::vector<std::pair<std::string, int>> masPedidos;
};

// Controlador (GRASP): atiende las operaciones sobre los locales y el resumen de Inicio.
class ControladorLocales {
public:
    ControladorLocales(RepositorioLocales& locales, RepositorioMesas& mesas,
                       RepositorioPlatos& platos, RepositorioPedidos& pedidos);

    std::vector<std::unique_ptr<Establecimiento>> listar();
    std::unique_ptr<Establecimiento> buscar(int localId);  // lanza NoEncontrado
    Resumen resumen(int localId);

private:
    RepositorioLocales& locales_;
    RepositorioMesas& mesas_;
    RepositorioPlatos& platos_;
    RepositorioPedidos& pedidos_;
};
