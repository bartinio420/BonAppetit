// Bon Appetit - recomendador en C++. Es lo unico que hace C++; todo lo demas (formularios, sesion, personal,
// cocina, pedidos, instalacion de la base) es PHP.
// PHP lo ejecuta como proceso:  BonAppetit.exe <comando>   (JSON por stdin, JSON por stdout)
//
// Capas:  formulario HTML/JS -> PHP -> este programa -> Controlador -> Recomendador/ModeloIA -> Repositorios -> MySQL
//
// Comandos: recomendar | entrenar | vectores (que entendio el modelo BPR de cada plato; lo usa ia/comparar_cpp.py)

#include <cstdlib>
#include <iostream>
#include <iterator>

#include "../libs/json.hpp"
#include "controladores/ControladorRecomendador.h"
#include "datos/BaseDatos.h"
#include "datos/RepositorioModelo.h"
#include "datos/RepositorioPedidos.h"
#include "datos/RepositorioPerfiles.h"
#include "datos/RepositorioPlatos.h"
#include "datos/RepositorioValoraciones.h"

using nlohmann::json;

// Atiende un comando: se conecta a la base y se lo pasa al controlador. Siempre responde JSON, tambien si algo falla.
class Programa {
public:
    json ejecutar(const std::string& comando, std::istream& entrada) {
        try {
            const json datos = leer(entrada);
            conectar();
            const bool hayBpr = controlador_.cargarBpr(variable("BONAPPETIT_MODELO", "../ia/modelo"));
            if (comando == "recomendar") return recomendar(datos);
            if (comando == "entrenar") return entrenar();
            if (comando == "vectores" && hayBpr) return vectores();
            if (comando == "vectores") throw std::runtime_error("No se pudo leer el modelo BPR (carpeta ia/modelo)");
            throw std::invalid_argument("Comando desconocido: " + comando);
        } catch (const std::invalid_argument& e) {
            return error(400, e.what());
        } catch (const std::exception& e) {
            return error(500, e.what());
        }
    }

private:
    RepositorioPlatos platos_;
    RepositorioPedidos pedidos_;
    RepositorioValoraciones valoraciones_;
    RepositorioPerfiles perfiles_;
    RepositorioModelo modelos_;
    ControladorRecomendador controlador_{platos_, pedidos_, valoraciones_, perfiles_, modelos_};

    static json leer(std::istream& entrada) {
        const std::string texto((std::istreambuf_iterator<char>(entrada)), std::istreambuf_iterator<char>());
        return texto.empty() ? json::object() : json::parse(texto);
    }

    // Lee una variable de entorno; si no esta, usa el valor por defecto.
    static std::string variable(const char* nombre, const std::string& porDefecto) {
        const char* valor = std::getenv(nombre);
        return valor ? valor : porDefecto;
    }

    // Base de datos (Singleton: siempre es la misma instancia).
    static void conectar() {
        ConfiguracionBd config;
        config.host = variable("BONAPPETIT_BD_HOST", config.host);
        config.usuario = variable("BONAPPETIT_BD_USUARIO", config.usuario);
        config.clave = variable("BONAPPETIT_BD_CLAVE", config.clave);
        config.nombre = variable("BONAPPETIT_BD_NOMBRE", config.nombre);
        config.puerto = std::stoi(variable("BONAPPETIT_BD_PUERTO", std::to_string(config.puerto)));
        BaseDatos::instancia().abrir(config);
    }

    json recomendar(const json& datos) {
        const ResultadoRecomendacion r = controlador_.recomendarPara(datos.value("usuarioId", 0), datos.value("categoria", ""));
        json lista = json::array();
        for (const auto& rec : r.recomendaciones) {
            json item = platoJson(*rec.plato);
            item["puntaje"] = rec.puntaje;
            item["motivos"] = rec.motivos;
            lista.push_back(item);
        }
        return {{"ok", true}, {"recomendaciones", lista}};
    }

    json entrenar() {
        const auto e = controlador_.entrenar();
        return {{"ok", true},
                {"entrenado", e.entrenado},
                {"ejemplos", e.ejemplos},
                {"errorAntes", e.errorAntes},
                {"errorDespues", e.errorDespues}};
    }

    json vectores() {
        json carta = json::array();
        for (const auto& p : controlador_.cartaSegunBpr())
            carta.push_back({{"plato", p.nombre}, {"ingredientes", p.rasgos.ingredientes},
                             {"etiquetas", p.rasgos.etiquetas}, {"vector", p.vector}});
        return {{"ok", true}, {"carta", carta}};
    }

    static json platoJson(const Plato& p) {
        return {{"id", p.id()},
                {"nombre", p.nombre()},
                {"descripcion", p.descripcion()},
                {"categoria", p.categoria()},
                {"precio", p.precio()},
                {"vegetariano", p.esVegetariano()},
                {"sinGluten", p.esSinGluten()},
                {"picante", p.picante()},
                {"disponible", p.estaDisponible()},
                {"alergenos", p.alergenos()},
                {"validado", p.estaValidado()},
                {"validadoPor", p.validadoPorNombre()},
                {"validadoEn", p.validadoEn()}};
    }

    static json error(int codigo, const std::string& mensaje) {
        return {{"ok", false}, {"codigo", codigo}, {"error", mensaje}};
    }
};

int main(int argc, char** argv) {
    Programa programa;
    const json respuesta = programa.ejecutar(argc > 1 ? argv[1] : "", std::cin);
    std::cout << respuesta.dump() << "\n";
    return respuesta["ok"] == true ? 0 : 1;
}
