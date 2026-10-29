#pragma once
#include <mutex>
#include <string>

#include "../controladores/ControladorLocales.h"
#include "../controladores/ControladorMesas.h"
#include "../controladores/ControladorPedidos.h"
#include "../controladores/ControladorPlatos.h"
#include "../controladores/ControladorRecomendador.h"
#include "../controladores/ControladorSesion.h"

namespace httplib {
class Server;
struct Request;
struct Response;
}

// Capa de presentacion: recibe las peticiones HTTP de la interfaz web,
// convierte el JSON y le pasa el trabajo al controlador que corresponde.
// No tiene reglas del negocio: eso esta en los controladores y en el modelo.
class ServidorApi {
public:
    ServidorApi(std::string carpetaWeb, int puerto,
                ControladorLocales& locales, ControladorPlatos& platos, ControladorMesas& mesas,
                ControladorPedidos& pedidos, ControladorRecomendador& recomendador,
                ControladorSesion& sesion);
    void iniciar();  // se queda escuchando hasta que se cierre el programa

private:
    void registrarLocales(httplib::Server& servidor);
    void registrarPlatos(httplib::Server& servidor);
    void registrarMesas(httplib::Server& servidor);
    void registrarPedidos(httplib::Server& servidor);
    void registrarRecomendador(httplib::Server& servidor);
    void registrarSesion(httplib::Server& servidor);
    // Deja pasar la peticion solo si el rol del usuario puede verla; si no, responde 401/403 o redirige.
    bool autorizar(const httplib::Request& req, httplib::Response& res);

    std::string carpetaWeb_;
    int puerto_;
    std::mutex candado_;  // una peticion a la vez contra la base de datos

    ControladorLocales& locales_;
    ControladorPlatos& platos_;
    ControladorMesas& mesas_;
    ControladorPedidos& pedidos_;
    ControladorRecomendador& recomendador_;
    ControladorSesion& sesion_;
};
