#include "ModeloIA.h"

#include <algorithm>
#include <cmath>
#include <set>

#include "../../libs/json.hpp"
#include "Texto.h"

namespace {
double acotar(double x, double minimo, double maximo) { return std::max(minimo, std::min(maximo, x)); }

// Vocabulario inicial; el entrenamiento lo reemplaza con lo que aprende de los comentarios reales.
const std::map<std::string, double> VOCABULARIO_BASE = {
    {"rico", 1},    {"rica", 1},     {"delicioso", 1}, {"deliciosa", 1}, {"excelente", 1}, {"sabroso", 1},
    {"perfecto", 1}, {"genial", 1},  {"bueno", 1},     {"buena", 1},     {"recomendable", 1},
    {"lindo", 1},   {"mal", -1},     {"feo", -1},      {"malo", -1},   {"mala", -1},    {"horrible", -1}, {"frio", -1},     {"fria", -1},     {"salado", -1},
    {"insipido", -1}, {"pesimo", -1}, {"asqueroso", -1}, {"duro", -1},   {"crudo", -1},     {"caro", -1},
};

// Palabras que no aportan sentimiento por si solas (negaciones y relleno): no se aprenden.
const std::set<std::string> NEGACIONES = {"no", "nunca", "nada", "ni", "sin", "tampoco"};
const std::set<std::string> RELLENO = {"con", "que", "muy", "del", "los", "las", "una", "por", "pero", "mas", "fue", "era"};

// Una palabra a 1-2 posiciones despues de una negacion
// va con prefijo "!" ("no estaba rico" -> "!estaba", "!rico").
// shortcut: la ventana de 2 palabras no corta en puntuacion; subir a analisis de frases si hace falta.
std::vector<std::string> palabrasDe(const std::string& texto) {
    std::vector<std::string> palabras = separarPalabras(texto);
    int negadas = 0;  // cuantas palabras mas siguen bajo una negacion
    for (auto& palabra : palabras) {
        bool esNegacion = NEGACIONES.count(palabra) > 0;
        if (esNegacion) {
            negadas = 2;
        } else if (negadas > 0) {
            palabra.insert(palabra.begin(), '!');
            negadas--;
        }
    }
    return palabras;
}
}  // namespace

void ModeloIA::preparar(const std::vector<std::unique_ptr<Plato>>& menu,
                        const std::vector<Valoracion>& valoraciones, const std::map<int, int>& vecesPedido) {
    platos_.clear();
    porPlato_.clear();
    porUsuario_.clear();
    vectores_.clear();
    valoraciones_ = valoraciones;
    vecesPedido_ = vecesPedido;
    masPedido_ = 0;
    precioMaximo_ = 1;

    for (const auto& plato : menu) {
        platos_[plato->id()] = plato.get();
        precioMaximo_ = std::max(precioMaximo_, plato->precio());
        const auto rasgos = bpr_.rasgos(*plato);
        if (rasgos.ingredientes.empty()) continue;  // solo con etiquetas ("vegetariano") todo se pareceria a todo
        auto vector = bpr_.vectorDe(rasgos);
        if (!vector.empty()) vectores_[plato->id()] = std::move(vector);
    }
    for (const auto& par : vecesPedido) masPedido_ = std::max(masPedido_, par.second);
    for (int i = 0; i < static_cast<int>(valoraciones_.size()); i++) {
        porPlato_[valoraciones_[i].platoId].push_back(i);
        porUsuario_[valoraciones_[i].usuarioId].push_back(i);
    }
}

// Promedio de notas con "suavizado": con pocas valoraciones se acerca a 3 (neutro) para no fiarse de una sola.
double ModeloIA::calidad(int platoId, int ignorarValoracion) const {
    const double peso = 2.0;
    double suma = 3.0 * peso, n = peso;
    auto it = porPlato_.find(platoId);
    if (it != porPlato_.end()) {
        for (int i : it->second) {
            if (valoraciones_[i].id == ignorarValoracion && ignorarValoracion != 0) continue;
            suma += valoraciones_[i].calificacion;
            n += 1;
        }
    }
    return (suma / n - 1.0) / 4.0;
}

double ModeloIA::sentimientoTexto(const std::string& texto, bool& hayPalabras) const {
    double suma = 0;
    int n = 0;
    for (const auto& palabra : palabrasDe(texto)) {
        auto it = palabras_.find(palabra);
        double polaridad;
        if (it != palabras_.end()) {
            polaridad = it->second;
        } else if (palabra[0] == '!' && (it = palabras_.find(palabra.substr(1))) != palabras_.end()) {
            polaridad = -it->second;  // negada y sin ejemplos propios: se invierte
        } else {
            continue;
        }
        suma += polaridad;
        n++;
    }
    hayPalabras = n > 0;
    return n ? suma / n : 0;
}

double ModeloIA::sentimientoPlato(int platoId, int ignorarValoracion) const {
    double suma = 0;
    int n = 0;
    auto it = porPlato_.find(platoId);
    if (it != porPlato_.end()) {
        for (int i : it->second) {
            if (valoraciones_[i].id == ignorarValoracion && ignorarValoracion != 0) continue;
            // El tono del texto se promedia con la nota de esa misma opinion: un comentario sin palabras conocidas
            // ("poco queso") o con una sola buena ("estaba rica") no puede tapar un 1 o un 2 en estrellas.
            bool hay = false;
            double s = sentimientoTexto(valoraciones_[i].comentario, hay);
            double nota = (valoraciones_[i].calificacion - 3) / 2.0;
            suma += hay ? (s + nota) / 2 : nota;
            n++;
        }
    }
    return n ? (suma / n + 1.0) / 2.0 : 0.5;
}

// Afinidad segun el modelo BPR. El perfil del cliente es el promedio de los vectores de los platos que opino, ponderado
// por la nota (los que no le gustaron restan), y el puntaje de un plato es perfil . plato, igual que en ia/recomendar.py.
// Ese puntaje no tiene escala fija: se lleva a 0-1 segun cuanto se aleja del promedio de los platos que aun no opino
// (0.5 = como el promedio, o no hay con que calcularla), lo que conserva el orden del modelo.
double ModeloIA::afinidadBpr(int usuarioId, const Plato& plato) const {
    const double neutra = 0.5;
    const auto vector = vectores_.find(plato.id());
    const auto historial = porUsuario_.find(usuarioId);
    if (vector == vectores_.end() || usuarioId == 0 || historial == porUsuario_.end()) return neutra;

    std::vector<double> perfil(vector->second.size(), 0.0);
    std::set<int> usados;
    double peso = 0;
    for (int i : historial->second) {
        const Valoracion& v = valoraciones_[i];
        const auto otro = vectores_.find(v.platoId);
        const double opinion = (v.calificacion - 3) / 2.0;
        if (v.platoId == plato.id() || otro == vectores_.end() || opinion == 0) continue;
        for (size_t j = 0; j < perfil.size(); j++) perfil[j] += opinion * otro->second[j];
        peso += std::abs(opinion);
        usados.insert(v.platoId);
    }
    if (peso == 0) return neutra;
    for (double& x : perfil) x /= peso;

    double suma = 0, cuadrados = 0;
    int n = 0;
    for (const auto& par : vectores_) {
        if (usados.count(par.first)) continue;
        const double puntaje = ModeloBPR::producto(perfil, par.second);
        suma += puntaje;
        cuadrados += puntaje * puntaje;
        n++;
    }
    const double media = suma / n, varianza = cuadrados / n - media * media;  // n >= 1: al menos el propio plato
    if (varianza < 1e-9) return neutra;
    return 1.0 / (1.0 + std::exp(-(ModeloBPR::producto(perfil, vector->second) - media) / std::sqrt(varianza)));
}

// Parecido simple entre dos platos, de 0 a 1 (respaldo: solo si faltan los archivos del BPR): misma categoria pesa mas que el resto.
double ModeloIA::parecido(const Plato& a, const Plato& b) const {
    double p = 0;
    p += a.categoria() == b.categoria() ? 0.45 : 0;
    p += a.esVegetariano() == b.esVegetariano() ? 0.2 : 0;
    p += a.esSinGluten() == b.esSinGluten() ? 0.2 : 0;
    p += 0.15 * (1.0 - std::abs(a.precio() - b.precio()) / static_cast<double>(precioMaximo_));
    return p;
}

ModeloIA::Senales ModeloIA::senales(int usuarioId, const Plato& plato) const {
    return senales(usuarioId, plato, 0);
}

ModeloIA::Senales ModeloIA::senales(int usuarioId, const Plato& plato, int ignorarValoracion) const {
    Senales s;
    auto veces = vecesPedido_.find(plato.id());
    if (masPedido_ > 0 && veces != vecesPedido_.end()) s.popularidad = static_cast<double>(veces->second) / masPedido_;
    s.calidad = calidad(plato.id(), ignorarValoracion);
    s.sentimiento = sentimientoPlato(plato.id(), ignorarValoracion);

    if (bpr_.listo()) {
        s.afinidad = afinidadBpr(usuarioId, plato);
        return s;
    }

    // Sin BPR: promedio, ponderado por el parecido, de lo que el cliente opino de OTROS platos.
    double suma = 0, peso = 0;
    auto historial = porUsuario_.find(usuarioId);
    if (usuarioId != 0 && historial != porUsuario_.end()) {
        for (int i : historial->second) {
            const Valoracion& v = valoraciones_[i];
            auto otro = platos_.find(v.platoId);
            if (v.platoId == plato.id() || otro == platos_.end()) continue;
            double parecidoConOtro = parecido(plato, *otro->second);
            suma += (v.calificacion - 3) / 2.0 * parecidoConOtro;
            peso += parecidoConOtro;
        }
    }
    s.afinidad = peso > 0 ? (suma / peso + 1.0) / 2.0 : 0.5;
    return s;
}

double ModeloIA::puntuar(const Senales& s) const {
    return acotar(pesos_.sesgo + pesos_.popularidad * s.popularidad + pesos_.calidad * s.calidad +
                      pesos_.afinidad * s.afinidad + pesos_.sentimiento * s.sentimiento,
                  0.0, 1.0);
}

// Cada palabra que aparece en 2 o mas comentarios toma la polaridad de la nota media de esos comentarios.
void ModeloIA::aprenderVocabulario() {
    std::map<std::string, std::pair<double, int>> acumulado;  // palabra -> (suma de notas, comentarios)
    for (const auto& v : valoraciones_) {
        auto palabras = palabrasDe(v.comentario);
        std::sort(palabras.begin(), palabras.end());
        palabras.erase(std::unique(palabras.begin(), palabras.end()), palabras.end());
        for (const auto& palabra : palabras) {
            const std::string base = palabra[0] == '!' ? palabra.substr(1) : palabra;
            if (base.size() < 3 || RELLENO.count(base) || NEGACIONES.count(base)) continue;  // ignora "de", "con", "muy"...
            acumulado[palabra].first += v.calificacion;
            acumulado[palabra].second++;
        }
    }
    palabras_ = VOCABULARIO_BASE;
    for (const auto& par : acumulado) {
        if (par.second.second >= 2) palabras_[par.first] = acotar((par.second.first / par.second.second - 3.0) / 2.0, -1, 1);
    }
}

double ModeloIA::errorMedio(const std::vector<std::pair<Senales, double>>& ejemplos) const {
    double suma = 0;
    for (const auto& e : ejemplos) suma += std::pow(puntuar(e.first) - e.second, 2);
    return ejemplos.empty() ? 0 : suma / ejemplos.size();
}

ModeloIA::Entrenamiento ModeloIA::entrenar() {
    Entrenamiento resultado;
    if (palabras_.empty()) palabras_ = VOCABULARIO_BASE;
    aprenderVocabulario();

    // Ejemplo = senales del plato SIN contar la propia valoracion (si no, el modelo haria trampa) y la nota real (0-1).
    std::vector<std::pair<Senales, double>> ejemplos;
    for (const auto& v : valoraciones_) {
        auto plato = platos_.find(v.platoId);
        if (plato == platos_.end()) continue;
        ejemplos.push_back({senales(v.usuarioId, *plato->second, v.id), (v.calificacion - 1) / 4.0});
    }
    resultado.ejemplos = static_cast<int>(ejemplos.size());
    resultado.errorAntes = resultado.errorDespues = errorMedio(ejemplos);
    if (resultado.ejemplos < MINIMO_EJEMPLOS) return resultado;

    const double minimoAfinidad = bpr_.listo() ? AFINIDAD_MINIMA : 0.0;

    // Descenso de gradiente sobre el error cuadratico; los pesos no pueden ser negativos.
    // shortcut: sin validacion cruzada; con pocas valoraciones tiende a sobreajustar.
    const double tasa = 0.02;
    for (int epoca = 0; epoca < 100; epoca++) {
        for (const auto& e : ejemplos) {
            const Senales& s = e.first;
            double error = (pesos_.sesgo + pesos_.popularidad * s.popularidad + pesos_.calidad * s.calidad +
                            pesos_.afinidad * s.afinidad + pesos_.sentimiento * s.sentimiento) - e.second;
            pesos_.sesgo -= tasa * error;
            pesos_.popularidad = std::max(0.0, pesos_.popularidad - tasa * error * s.popularidad);
            pesos_.calidad = std::max(0.0, pesos_.calidad - tasa * error * s.calidad);
            pesos_.afinidad = std::max(minimoAfinidad, pesos_.afinidad - tasa * error * s.afinidad);
            pesos_.sentimiento = std::max(0.0, pesos_.sentimiento - tasa * error * s.sentimiento);
        }
    }
    resultado.errorDespues = errorMedio(ejemplos);
    resultado.entrenado = true;
    return resultado;
}

std::string ModeloIA::aJson() const {
    nlohmann::json j;
    j["pesos"] = {{"sesgo", pesos_.sesgo},
                  {"popularidad", pesos_.popularidad},
                  {"calidad", pesos_.calidad},
                  {"afinidad", pesos_.afinidad},
                  {"sentimiento", pesos_.sentimiento}};
    j["palabras"] = palabras_;
    return j.dump();
}

// Sube el peso de la afinidad al minimo, descontando del sesgo lo que sumaria un plato neutro (0.5): su puntaje no cambia.
void ModeloIA::asegurarAfinidad() {
    if (!bpr_.listo() || pesos_.afinidad >= AFINIDAD_MINIMA) return;
    pesos_.sesgo -= 0.5 * (AFINIDAD_MINIMA - pesos_.afinidad);
    pesos_.afinidad = AFINIDAD_MINIMA;
}

void ModeloIA::desdeJson(const std::string& texto) {
    palabras_ = VOCABULARIO_BASE;
    if (texto.empty()) return;
    auto j = nlohmann::json::parse(texto, nullptr, false);
    if (j.is_discarded()) return;  // modelo guardado ilegible: se usan los valores iniciales
    const auto& p = j.value("pesos", nlohmann::json::object());
    pesos_.sesgo = p.value("sesgo", pesos_.sesgo);
    pesos_.popularidad = p.value("popularidad", pesos_.popularidad);
    pesos_.calidad = p.value("calidad", pesos_.calidad);
    pesos_.afinidad = p.value("afinidad", pesos_.afinidad);
    pesos_.sentimiento = p.value("sentimiento", pesos_.sentimiento);
    asegurarAfinidad();
    if (j.contains("palabras")) palabras_ = j["palabras"].get<std::map<std::string, double>>();
}

