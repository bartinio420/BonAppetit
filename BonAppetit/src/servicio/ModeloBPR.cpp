#include "ModeloBPR.h"

#include <algorithm>
#include <cmath>
#include <fstream>

#include "../../libs/json.hpp"
#include "Texto.h"

namespace {
// Iguala singular y plural: "tomates" y "tomate" -> "tomat"; "limones" y "limon" -> "limon".
std::string raiz(std::string palabra) {
    if (palabra.size() <= 3) return palabra;
    if (palabra.back() == 's') palabra.pop_back();
    if (palabra.back() == 'e') palabra.pop_back();
    return palabra;
}

std::string unir(const std::vector<std::string>& palabras, size_t desde, size_t cuantas) {
    std::string frase;
    for (size_t i = desde; i < desde + cuantas; i++) frase += (frase.empty() ? "" : " ") + raiz(palabras[i]);
    return frase;
}
}  // namespace

bool ModeloBPR::cargar(const std::string& carpeta) {
    w_.clear();
    ingredientes_.clear();
    etiquetas_.clear();
    diccionario_.clear();
    try {
        std::ifstream archivoMeta(carpeta + "/modelo_bpr.json"), archivoDiccionario(carpeta + "/diccionario_es.json");
        std::ifstream archivoW(carpeta + "/W.f32", std::ios::binary | std::ios::ate);
        if (!archivoMeta || !archivoDiccionario || !archivoW) return false;

        const auto meta = nlohmann::json::parse(archivoMeta);
        k_ = meta.at("k");
        pesoEtiquetas_ = meta.at("peso_etiquetas");
        int fila = 0;
        for (const auto& i : meta.at("ingredientes")) ingredientes_[i.at("nombre")] = {fila++, i.at("raro") ? i.at("idf").get<double>() : 0.0};
        for (const auto& e : meta.at("etiquetas")) etiquetas_[e.at("nombre")] = {fila++, e.at("idf")};

        const auto diccionario = nlohmann::json::parse(archivoDiccionario);  // items() no lo mantiene vivo
        for (const auto& par : diccionario.items()) {
            const auto palabras = separarPalabras(par.key());
            palabrasPorClave_ = std::max(palabrasPorClave_, palabras.size());
            diccionario_[unir(palabras, 0, palabras.size())] = {par.value().at("ingredientes"), par.value().at("etiquetas")};
        }

        const size_t numeros = static_cast<size_t>(fila) * k_;
        if (static_cast<size_t>(archivoW.tellg()) != numeros * sizeof(float)) return false;
        std::vector<float> w(numeros);
        archivoW.seekg(0);
        if (!archivoW.read(reinterpret_cast<char*>(w.data()), numeros * sizeof(float))) return false;
        w_ = std::move(w);
        return true;
    } catch (const nlohmann::json::exception&) {
        return false;  // archivo danado: el recomendador sigue con el parecido simple
    }
}

// Busca primero la frase mas larga ("helado de vainilla" antes que "helado"). "sin queso" no cuenta como queso.
void ModeloBPR::reconocer(const std::string& texto, Rasgos& r) const {
    const auto palabras = separarPalabras(texto);
    bool negado = false;
    for (size_t i = 0; i < palabras.size();) {
        size_t largo = std::min(palabrasPorClave_, palabras.size() - i);
        auto it = diccionario_.end();
        for (; largo > 0; largo--)
            if ((it = diccionario_.find(unir(palabras, i, largo))) != diccionario_.end()) break;
        if (it != diccionario_.end() && !negado) {
            r.ingredientes.insert(it->second.ingredientes.begin(), it->second.ingredientes.end());
            r.etiquetas.insert(it->second.etiquetas.begin(), it->second.etiquetas.end());
        }
        negado = it == diccionario_.end() && palabras[i] == "sin";
        i += std::max<size_t>(largo, 1);
    }
}

ModeloBPR::Rasgos ModeloBPR::rasgos(const Plato& plato) const {
    Rasgos r;
    reconocer(plato.nombre(), r);
    reconocer(plato.descripcion(), r);
    reconocer(plato.categoria(), r);
    if (plato.esVegetariano()) reconocer("vegetariano", r);
    if (plato.esSinGluten()) reconocer("sin gluten", r);
    return r;
}

// Igual que vector_plato @ W en ia/recomendar.py: cada bloque se normaliza, las etiquetas pesan menos y se normaliza el total.
std::vector<double> ModeloBPR::vectorDe(const Rasgos& rasgos) const {
    const auto columnas = [](const std::set<std::string>& nombres, const std::map<std::string, Columna>& tabla, double peso) {
        std::vector<Columna> c;
        double norma = 0;
        for (const auto& nombre : nombres) {
            const auto it = tabla.find(nombre);
            if (it == tabla.end() || it->second.peso == 0) continue;
            c.push_back(it->second);
            norma += it->second.peso * it->second.peso;
        }
        for (auto& x : c) x.peso *= peso / std::sqrt(norma);
        return c;
    };
    auto usadas = columnas(rasgos.ingredientes, ingredientes_, 1.0);
    const auto deEtiquetas = columnas(rasgos.etiquetas, etiquetas_, pesoEtiquetas_);
    usadas.insert(usadas.end(), deEtiquetas.begin(), deEtiquetas.end());
    if (!listo() || usadas.empty()) return {};

    double norma = 0;
    for (const auto& c : usadas) norma += c.peso * c.peso;
    std::vector<double> q(k_, 0.0);
    for (const auto& c : usadas)
        for (int j = 0; j < k_; j++) q[j] += c.peso / std::sqrt(norma) * w_[static_cast<size_t>(c.fila) * k_ + j];
    return q;
}

double ModeloBPR::producto(const std::vector<double>& a, const std::vector<double>& b) {
    double suma = 0;
    for (size_t i = 0; i < a.size() && i < b.size(); i++) suma += a[i] * b[i];
    return suma;
}
