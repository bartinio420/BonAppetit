#include "ControladorRecomendador.h"

#include <stdexcept>

ControladorRecomendador::ControladorRecomendador(RepositorioPlatos& platos, RepositorioPedidos& pedidos,
                                                 RepositorioValoraciones& valoraciones,
                                                 RepositorioPerfiles& perfiles, RepositorioModelo& modelos)
    : platos_(platos), pedidos_(pedidos), valoraciones_(valoraciones), perfiles_(perfiles), modelos_(modelos) {}

std::vector<Valoracion> ControladorRecomendador::todasLasValoraciones() {
    std::vector<Valoracion> todas;
    for (const auto& v : valoraciones_.listar()) todas.push_back(*v);
    return todas;
}

ResultadoRecomendacion ControladorRecomendador::recomendar(const Preferencias& preferencias) {
    if (preferencias.picanteMaximo < 0 || preferencias.picanteMaximo > 3)
        throw std::invalid_argument("El nivel de picante va de 0 a 3");
    if (preferencias.presupuesto < 0) throw std::invalid_argument("El presupuesto no puede ser negativo");

    Preferencias efectivas = preferencias;
    const auto valoraciones = todasLasValoraciones();
    for (const auto& v : valoraciones)
        if (v.usuarioId == efectivas.usuarioId && efectivas.usuarioId != 0 && v.esRechazo())
            efectivas.rechazados.insert(v.platoId);

    recomendador_.modelo().desdeJson(modelos_.cargar());

    ResultadoRecomendacion resultado;
    resultado.menu = platos_.listar();
    resultado.recomendaciones =
        recomendador_.recomendar(resultado.menu, efectivas, pedidos_.vecesPedidoPorPlato(), valoraciones);
    return resultado;
}

ResultadoRecomendacion ControladorRecomendador::recomendarPara(int usuarioId, const std::string& categoria,
                                                               int presupuesto) {
    Preferencias p = perfiles_.cargar(usuarioId);
    p.categoria = categoria;
    if (presupuesto > 0) p.presupuesto = presupuesto;
    return recomendar(p);
}

ModeloIA::Entrenamiento ControladorRecomendador::entrenar() {
    const auto menu = platos_.listar();
    ModeloIA& modelo = recomendador_.modelo();
    modelo.desdeJson(modelos_.cargar());  // sigue desde los pesos ya entrenados
    modelo.preparar(menu, todasLasValoraciones(), pedidos_.vecesPedidoPorPlato());
    auto resultado = modelo.entrenar();
    if (resultado.entrenado) modelos_.guardar(modelo.aJson());
    return resultado;
}
