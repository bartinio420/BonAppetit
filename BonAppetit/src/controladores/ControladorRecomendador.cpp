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

ResultadoRecomendacion ControladorRecomendador::recomendarPara(int usuarioId, const std::string& categoria) {
    Preferencias p = perfiles_.cargar(usuarioId);
    p.categoria = categoria;
    return recomendar(p);
}

std::vector<ControladorRecomendador::PlatoBpr> ControladorRecomendador::cartaSegunBpr() {
    const ModeloBPR& bpr = recomendador_.modelo().bpr();
    std::vector<PlatoBpr> carta;
    for (const auto& plato : platos_.listar()) {
        const auto rasgos = bpr.rasgos(*plato);
        carta.push_back({plato->nombre(), rasgos, bpr.vectorDe(rasgos)});
    }
    return carta;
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
