// Bon Appetit - nucleo orientado a objetos en C++.
// PHP lo ejecuta como proceso:  BonAppetit.exe <comando>   (JSON por stdin, JSON por stdout)
//
// Capas:  formulario HTML/JS -> PHP -> este programa -> Controladores -> Modelo -> Repositorios -> MySQL
//
// Comandos: instalar | login | platos | recomendar | entrenar

#include <cstdlib>
#include <iostream>
#include <iterator>

#include "../libs/json.hpp"
#include "controladores/ControladorLocales.h"
#include "controladores/ControladorMesas.h"
#include "controladores/ControladorPedidos.h"
#include "controladores/ControladorPlatos.h"
#include "controladores/ControladorRecomendador.h"
#include "controladores/ControladorSesion.h"
#include "controladores/Errores.h"
#include "datos/BaseDatos.h"
#include "datos/RepositorioLocales.h"
#include "datos/RepositorioMesas.h"
#include "datos/RepositorioModelo.h"
#include "datos/RepositorioPedidos.h"
#include "datos/RepositorioPerfiles.h"
#include "datos/RepositorioPlatos.h"
#include "datos/RepositorioUsuarios.h"
#include "datos/RepositorioValoraciones.h"

using nlohmann::json;

// Lee una variable de entorno; si no esta, usa el valor por defecto.
static std::string variable(const char* nombre, const std::string& porDefecto) {
    const char* valor = std::getenv(nombre);
    return valor ? valor : porDefecto;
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
            {"alergenos", p.alergenos()}};
}

int main(int argc, char** argv) {
    // Con json::object() el cuerpo vacio se trata como {} y no como null.
    const std::string comando = argc > 1 ? argv[1] : "";
    json salida;

    try {
        const std::string texto((std::istreambuf_iterator<char>(std::cin)), std::istreambuf_iterator<char>());
        const json entrada = texto.empty() ? json::object() : json::parse(texto);

        // 1) Base de datos (Singleton: siempre es la misma instancia)
        ConfiguracionBd config;
        config.host = variable("BONAPPETIT_BD_HOST", config.host);
        config.usuario = variable("BONAPPETIT_BD_USUARIO", config.usuario);
        config.clave = variable("BONAPPETIT_BD_CLAVE", config.clave);
        config.nombre = variable("BONAPPETIT_BD_NOMBRE", config.nombre);
        config.puerto = std::stoi(variable("BONAPPETIT_BD_PUERTO", std::to_string(config.puerto)));

        BaseDatos& bd = BaseDatos::instancia();
        bd.abrir(config);

        // 2) Se instancian los repositorios (acceso a datos)
        RepositorioLocales repoLocales;
        RepositorioPlatos repoPlatos;
        RepositorioMesas repoMesas;
        RepositorioPedidos repoPedidos;
        RepositorioUsuarios repoUsuarios;
        RepositorioValoraciones repoValoraciones;
        RepositorioPerfiles repoPerfiles;
        RepositorioModelo repoModelo;

        // 3) Se instancian los controladores y se les pasan los repositorios que necesitan
        ControladorLocales controladorLocales(repoLocales, repoMesas, repoPlatos, repoPedidos);
        ControladorPlatos controladorPlatos(repoPlatos);
        ControladorMesas controladorMesas(repoMesas, repoPedidos);
        ControladorPedidos controladorPedidos(repoLocales, repoMesas, repoPlatos, repoPedidos);
        ControladorRecomendador controladorRecomendador(repoPlatos, repoPedidos, repoValoraciones, repoPerfiles,
                                                        repoModelo);
        ControladorSesion controladorSesion(repoUsuarios);
        // shortcut: locales, mesas y pedidos estan instanciados pero sin comando todavia; agregar cuando se hagan sus pantallas.
        (void)controladorLocales;
        (void)controladorMesas;
        (void)controladorPedidos;

        // 4) Se despacha el comando al controlador que corresponde
        if (comando == "instalar") {
            bd.crearTablas();
            bd.cargarDatosIniciales();
            salida = {{"ok", true}};
        } else if (comando == "login") {
            Sesion sesion = controladorSesion.iniciar(entrada.value("usuario", ""), entrada.value("clave", ""));
            salida = {{"ok", true},
                      {"usuario", {{"id", sesion.usuario->id()},
                                   {"nombre", sesion.usuario->nombre()},
                                   {"rol", sesion.usuario->rol()},
                                   {"pagina", sesion.usuario->paginaInicio()}}}};
        } else if (comando == "platos") {
            json lista = json::array();
            for (const auto& plato : controladorPlatos.listar()) lista.push_back(platoJson(*plato));
            salida = {{"ok", true}, {"platos", lista}};
        } else if (comando == "recomendar") {
            ResultadoRecomendacion r = controladorRecomendador.recomendarPara(
                entrada.value("usuarioId", 0), entrada.value("categoria", ""), entrada.value("presupuesto", 0));
            json lista = json::array();
            for (const auto& rec : r.recomendaciones) {
                json item = platoJson(*rec.plato);
                item["puntaje"] = rec.puntaje;
                item["motivos"] = rec.motivos;
                lista.push_back(item);
            }
            salida = {{"ok", true}, {"recomendaciones", lista}};
        } else if (comando == "entrenar") {
            auto e = controladorRecomendador.entrenar();
            salida = {{"ok", true},
                      {"entrenado", e.entrenado},
                      {"ejemplos", e.ejemplos},
                      {"errorAntes", e.errorAntes},
                      {"errorDespues", e.errorDespues}};
        } else {
            throw std::invalid_argument("Comando desconocido: " + comando);
        }
    } catch (const NoAutorizado& e) {
        salida = {{"ok", false}, {"codigo", 401}, {"error", e.what()}};
    } catch (const NoEncontrado& e) {
        salida = {{"ok", false}, {"codigo", 404}, {"error", e.what()}};
    } catch (const std::invalid_argument& e) {
        salida = {{"ok", false}, {"codigo", 400}, {"error", e.what()}};
    } catch (const std::exception& e) {
        salida = {{"ok", false}, {"codigo", 500}, {"error", e.what()}};
    }

    std::cout << salida.dump() << "\n";
    return salida["ok"] == true ? 0 : 1;
}
