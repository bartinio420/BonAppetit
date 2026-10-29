#include "Recomendador.h"

#include <algorithm>
#include <cmath>

bool Recomendador::cumple(const Plato& plato, const Preferencias& p) const {
    if (!plato.estaDisponible()) return false;
    if (p.rechazados.count(plato.id())) return false;
    for (int alergeno : plato.alergenos())
        if (p.alergias.count(alergeno)) return false;
    if (p.vegetariano && !plato.esVegetariano()) return false;
    if (p.sinGluten && !plato.esSinGluten()) return false;
    if (plato.picante() > p.picanteMaximo) return false;
    if (p.presupuesto > 0 && plato.precio() > p.presupuesto) return false;
    if (!p.categoria.empty() && plato.categoria() != p.categoria) return false;
    return true;
}

std::vector<Recomendacion> Recomendador::recomendar(const std::vector<std::unique_ptr<Plato>>& menu,
                                                    const Preferencias& preferencias,
                                                    const std::map<int, int>& vecesPedido,
                                                    const std::vector<Valoracion>& valoraciones,
                                                    std::size_t maximo) {
    modelo_.preparar(menu, valoraciones, vecesPedido);

    std::vector<Recomendacion> resultado;
    for (const auto& plato : menu) {
        if (!cumple(*plato, preferencias)) continue;

        const auto senales = modelo_.senales(preferencias.usuarioId, *plato);
        Recomendacion r;
        r.plato = plato.get();
        r.puntaje = static_cast<int>(std::lround(100 * modelo_.puntuar(senales)));

        if (preferencias.vegetariano) r.motivos.push_back("Vegetariano");
        if (preferencias.sinGluten) r.motivos.push_back("Sin gluten");
        if (senales.afinidad >= 0.65) r.motivos.push_back("Parecido a platos que te gustaron");
        if (senales.calidad >= 0.7) r.motivos.push_back("Muy bien calificado");
        if (senales.sentimiento >= 0.7) r.motivos.push_back("Buenos comentarios");
        if (senales.popularidad >= 0.5) r.motivos.push_back("De los mas pedidos");
        if (plato->minutosPreparacion() <= 10) r.motivos.push_back("Sale rapido");

        resultado.push_back(std::move(r));
    }

    std::stable_sort(resultado.begin(), resultado.end(),
                     [](const Recomendacion& a, const Recomendacion& b) { return a.puntaje > b.puntaje; });
    if (resultado.size() > maximo) resultado.resize(maximo);
    return resultado;
}
