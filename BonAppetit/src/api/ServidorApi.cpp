#include "ServidorApi.h"

#include <iostream>
#include <stdexcept>

#include "../../libs/httplib.h"
#include "../../libs/json.hpp"
#include "../controladores/Errores.h"

using json = nlohmann::json;
using httplib::Request;
using httplib::Response;

namespace {

// ------------------------------------------------ objetos del modelo -> JSON

json aJson(const Plato& p) {
    return {{"id", p.id()},
            {"nombre", p.nombre()},
            {"descripcion", p.descripcion()},
            {"categoria", p.categoria()},  // llamada polimorfica
            {"minutos", p.minutosPreparacion()},
            {"precio", p.precio()},
            {"vegetariano", p.esVegetariano()},
            {"sinGluten", p.esSinGluten()},
            {"picante", p.picante()},
            {"disponible", p.estaDisponible()}};
}

json aJson(const Establecimiento& l) {
    return {{"id", l.id()},
            {"nombre", l.nombre()},
            {"direccion", l.direccion()},
            {"tipo", l.tipo()},
            {"usaMesas", l.usaMesas()}};
}

json aJson(const Mesa& m) {
    return {{"id", m.id()},
            {"numero", m.numero()},
            {"capacidad", m.capacidad()},
            {"estado", aTexto(m.estado())}};
}

json aJson(const Pedido& p) {
    json items = json::array();
    for (const auto& i : p.items())
        items.push_back({{"platoId", i.platoId},
                         {"nombre", i.nombrePlato},
                         {"cantidad", i.cantidad},
                         {"precioUnitario", i.precioUnitario},
                         {"nota", i.nota},
                         {"subtotal", i.subtotal()}});
    return {{"id", p.id()},
            {"localId", p.localId()},
            {"mesaId", p.mesaId()},
            {"mesaNumero", p.mesaNumero()},
            {"cliente", p.cliente()},
            {"estado", aTexto(p.estado())},
            {"activo", p.estaActivo()},
            {"creado", p.creado()},
            {"items", items},
            {"total", p.total()}};
}

template <typename T>
json listaAJson(const std::vector<std::unique_ptr<T>>& lista) {
    json arreglo = json::array();
    for (const auto& elemento : lista) arreglo.push_back(aJson(*elemento));
    return arreglo;
}

// ------------------------------------------------ JSON -> datos de entrada

DatosPlato datosPlatoDesdeJson(const json& j) {
    DatosPlato d;
    d.nombre = j.value("nombre", "");
    d.descripcion = j.value("descripcion", "");
    d.precio = j.value("precio", 0);
    d.vegetariano = j.value("vegetariano", false);
    d.sinGluten = j.value("sinGluten", false);
    d.picante = j.value("picante", 0);
    d.disponible = j.value("disponible", true);
    return d;
}

int parametroEntero(const Request& req, const char* nombre) {
    if (!req.has_param(nombre)) throw std::invalid_argument(std::string("Falta el parámetro ") + nombre);
    return std::stoi(req.get_param_value(nombre));
}

int idDeLaRuta(const Request& req) { return std::stoi(req.matches[1]); }

std::string tokenDeSesion(const Request& req) {
    const std::string cookies = req.get_header_value("Cookie");
    const std::string clave = "sesion=";
    for (size_t inicio = 0; inicio < cookies.size();) {
        size_t fin = cookies.find(';', inicio);
        if (fin == std::string::npos) fin = cookies.size();
        size_t desde = cookies.find_first_not_of(' ', inicio);
        if (desde < fin && cookies.compare(desde, clave.size(), clave) == 0)
            return cookies.substr(desde + clave.size(), fin - desde - clave.size());
        inicio = fin + 1;
    }
    return "";
}

// Lo que se puede ver sin sesion: el login y lo que el login necesita para dibujarse.
bool esPublica(const Request& req) {
    const std::string& ruta = req.path;
    return ruta == "/login.html" || ruta == "/login.js" || ruta == "/estilos.css" ||
           ruta.rfind("/img/", 0) == 0 || (ruta == "/api/login" && req.method == "POST");
}

// Lo que tambien puede usar un cliente. Todo lo demas es solo para el personal.
bool permitidaAlCliente(const Request& req) {
    const std::string& ruta = req.path;
    return ruta == "/cliente.html" || ruta == "/cliente.js" || ruta == "/api/sesion" ||
           ruta == "/api/logout" || (ruta == "/api/platos" && req.method == "GET") ||
           (ruta == "/api/recomendar" && req.method == "POST");
}

void responder(Response& res, const json& cuerpo, int codigo = 200) {
    res.status = codigo;
    res.set_content(cuerpo.dump(), "application/json");
}

}  // namespace

ServidorApi::ServidorApi(std::string carpetaWeb, int puerto,
                         ControladorLocales& locales, ControladorPlatos& platos, ControladorMesas& mesas,
                         ControladorPedidos& pedidos, ControladorRecomendador& recomendador,
                         ControladorSesion& sesion)
    : carpetaWeb_(std::move(carpetaWeb)),
      puerto_(puerto),
      locales_(locales),
      platos_(platos),
      mesas_(mesas),
      pedidos_(pedidos),
      recomendador_(recomendador),
      sesion_(sesion) {}

void ServidorApi::iniciar() {
    httplib::Server servidor;

    if (!servidor.set_mount_point("/", carpetaWeb_))
        throw std::runtime_error("No se encontro la carpeta de la interfaz: " + carpetaWeb_);

    // Cualquier excepcion del modelo o de un controlador termina como {"error": "..."}
    servidor.set_exception_handler([](const Request&, Response& res, std::exception_ptr ep) {
        std::string mensaje = "Error interno";
        int codigo = 500;
        try {
            std::rethrow_exception(ep);
        } catch (const NoEncontrado& e) {
            codigo = 404;
            mensaje = e.what();
        } catch (const NoAutorizado& e) {
            codigo = 401;
            mensaje = e.what();
        } catch (const std::logic_error& e) {  // invalid_argument y reglas del modelo
            codigo = 400;
            mensaje = e.what();
        } catch (const json::exception&) {
            codigo = 400;
            mensaje = "Los datos enviados no son válidos";
        } catch (const std::exception& e) {
            mensaje = e.what();
        }
        responder(res, json{{"error", mensaje}}, codigo);
    });

    // Antes de cualquier ruta o archivo de web/ se revisa la sesion y el rol.
    servidor.set_pre_routing_handler([this](const Request& req, Response& res) {
        return autorizar(req, res) ? httplib::Server::HandlerResponse::Unhandled
                                   : httplib::Server::HandlerResponse::Handled;
    });

    registrarSesion(servidor);
    registrarLocales(servidor);
    registrarPlatos(servidor);
    registrarMesas(servidor);
    registrarPedidos(servidor);
    registrarRecomendador(servidor);

    std::cout << "Bon Appetit funcionando en http://localhost:" << puerto_ << "\n"
              << "(Ctrl + C para detener)" << std::endl;
    if (!servidor.listen("127.0.0.1", puerto_))
        throw std::runtime_error("No se pudo usar el puerto " + std::to_string(puerto_) +
                                 ". Puede que el programa ya este abierto.");
}

// ----------------------------------------------------------------- locales

void ServidorApi::registrarLocales(httplib::Server& servidor) {
    servidor.Get("/api/locales", [this](const Request&, Response& res) {
        std::lock_guard<std::mutex> bloqueo(candado_);
        responder(res, listaAJson(locales_.listar()));
    });

    servidor.Get("/api/resumen", [this](const Request& req, Response& res) {
        std::lock_guard<std::mutex> bloqueo(candado_);
        Resumen r = locales_.resumen(parametroEntero(req, "local"));

        json masPedidos = json::array();
        for (const auto& par : r.masPedidos) masPedidos.push_back({{"nombre", par.first}, {"veces", par.second}});

        responder(res, {{"pedidosActivos", r.pedidosActivos},
                        {"mesasOcupadas", r.mesasOcupadas},
                        {"mesasTotal", r.mesasTotal},
                        {"ventasHoy", r.ventasHoy},
                        {"platosDisponibles", r.platosDisponibles},
                        {"masPedidos", masPedidos}});
    });
}

// ------------------------------------------------------------------ platos

void ServidorApi::registrarPlatos(httplib::Server& servidor) {
    servidor.Get("/api/platos", [this](const Request&, Response& res) {
        std::lock_guard<std::mutex> bloqueo(candado_);
        responder(res, listaAJson(platos_.listar()));
    });

    servidor.Post("/api/platos", [this](const Request& req, Response& res) {
        std::lock_guard<std::mutex> bloqueo(candado_);
        json datos = json::parse(req.body);
        auto plato = platos_.crear(datos.value("categoria", ""), datosPlatoDesdeJson(datos));
        responder(res, aJson(*plato), 201);
    });

    servidor.Put(R"(/api/platos/(\d+))", [this](const Request& req, Response& res) {
        std::lock_guard<std::mutex> bloqueo(candado_);
        json datos = json::parse(req.body);
        auto plato = platos_.actualizar(idDeLaRuta(req), datos.value("categoria", ""), datosPlatoDesdeJson(datos));
        responder(res, aJson(*plato));
    });

    servidor.Delete(R"(/api/platos/(\d+))", [this](const Request& req, Response& res) {
        std::lock_guard<std::mutex> bloqueo(candado_);
        platos_.eliminar(idDeLaRuta(req));
        responder(res, {{"ok", true}});
    });
}

// ------------------------------------------------------------------- mesas

void ServidorApi::registrarMesas(httplib::Server& servidor) {
    servidor.Get("/api/mesas", [this](const Request& req, Response& res) {
        std::lock_guard<std::mutex> bloqueo(candado_);
        responder(res, listaAJson(mesas_.listarPorLocal(parametroEntero(req, "local"))));
    });

    servidor.Put(R"(/api/mesas/(\d+)/estado)", [this](const Request& req, Response& res) {
        std::lock_guard<std::mutex> bloqueo(candado_);
        std::string estado = json::parse(req.body).value("estado", "");
        responder(res, aJson(*mesas_.cambiarEstado(idDeLaRuta(req), estado)));
    });
}

// ----------------------------------------------------------------- pedidos

void ServidorApi::registrarPedidos(httplib::Server& servidor) {
    servidor.Get("/api/pedidos", [this](const Request& req, Response& res) {
        std::lock_guard<std::mutex> bloqueo(candado_);
        responder(res, listaAJson(pedidos_.listarPorLocal(parametroEntero(req, "local"))));
    });

    servidor.Post("/api/pedidos", [this](const Request& req, Response& res) {
        std::lock_guard<std::mutex> bloqueo(candado_);
        json datos = json::parse(req.body);

        std::vector<LineaPedido> lineas;
        for (const auto& item : datos.value("items", json::array())) {
            LineaPedido linea;
            linea.platoId = item.value("platoId", 0);
            linea.cantidad = item.value("cantidad", 1);
            linea.nota = item.value("nota", "");
            lineas.push_back(linea);
        }

        auto pedido = pedidos_.crear(datos.value("localId", 0), datos.value("mesaId", 0),
                                     datos.value("cliente", ""), lineas);
        responder(res, aJson(*pedido), 201);
    });

    servidor.Put(R"(/api/pedidos/(\d+)/avanzar)", [this](const Request& req, Response& res) {
        std::lock_guard<std::mutex> bloqueo(candado_);
        responder(res, aJson(*pedidos_.avanzar(idDeLaRuta(req))));
    });

    servidor.Put(R"(/api/pedidos/(\d+)/cancelar)", [this](const Request& req, Response& res) {
        std::lock_guard<std::mutex> bloqueo(candado_);
        responder(res, aJson(*pedidos_.cancelar(idDeLaRuta(req))));
    });
}

// ------------------------------------------------------------- recomendador

void ServidorApi::registrarRecomendador(httplib::Server& servidor) {
    servidor.Post("/api/recomendar", [this](const Request& req, Response& res) {
        std::lock_guard<std::mutex> bloqueo(candado_);
        json datos = json::parse(req.body);

        Preferencias preferencias;
        preferencias.vegetariano = datos.value("vegetariano", false);
        preferencias.sinGluten = datos.value("sinGluten", false);
        preferencias.picanteMaximo = datos.value("picanteMaximo", 3);
        preferencias.presupuesto = datos.value("presupuesto", 0);
        preferencias.categoria = datos.value("categoria", "");

        ResultadoRecomendacion resultado = recomendador_.recomendar(preferencias);

        json respuesta = json::array();
        for (const Recomendacion& r : resultado.recomendaciones) {
            json plato = aJson(*r.plato);
            plato["motivos"] = r.motivos;
            plato["puntaje"] = r.puntaje;
            respuesta.push_back(plato);
        }
        responder(res, respuesta);
    });
}

// ------------------------------------------------------------------ sesion

bool ServidorApi::autorizar(const Request& req, Response& res) {
    if (esPublica(req)) return true;

    std::unique_ptr<Usuario> usuario;
    {
        std::lock_guard<std::mutex> bloqueo(candado_);
        usuario = sesion_.usuarioDe(tokenDeSesion(req));
    }
    const bool esApi = req.path.rfind("/api/", 0) == 0;

    if (!usuario) {
        if (esApi) responder(res, json{{"error", "Tienes que iniciar sesión"}}, 401);
        else res.set_redirect("/login.html");
        return false;
    }
    if (!usuario->esPersonal() && !permitidaAlCliente(req)) {
        if (esApi) responder(res, json{{"error", "Esta acción es solo para el personal"}}, 403);
        else res.set_redirect(usuario->paginaInicio());  // polimorfismo: cada rol sabe su pantalla
        return false;
    }
    return true;
}

void ServidorApi::registrarSesion(httplib::Server& servidor) {
    servidor.Post("/api/login", [this](const Request& req, Response& res) {
        std::lock_guard<std::mutex> bloqueo(candado_);
        json datos = json::parse(req.body);
        Sesion sesion = sesion_.iniciar(datos.value("usuario", ""), datos.value("clave", ""));

        res.set_header("Set-Cookie", "sesion=" + sesion.token + "; Path=/; HttpOnly; SameSite=Strict");
        responder(res, {{"nombre", sesion.usuario->nombre()},
                        {"rol", sesion.usuario->rol()},
                        {"redirigir", sesion.usuario->paginaInicio()}});
    });

    servidor.Post("/api/logout", [this](const Request& req, Response& res) {
        std::lock_guard<std::mutex> bloqueo(candado_);
        sesion_.cerrar(tokenDeSesion(req));
        res.set_header("Set-Cookie", "sesion=; Path=/; HttpOnly; SameSite=Strict; Max-Age=0");
        responder(res, json{{"ok", true}});
    });

    servidor.Get("/api/sesion", [this](const Request& req, Response& res) {
        std::lock_guard<std::mutex> bloqueo(candado_);
        auto usuario = sesion_.usuarioDe(tokenDeSesion(req));
        if (!usuario) throw NoAutorizado("Tienes que iniciar sesión");
        responder(res, {{"nombre", usuario->nombre()}, {"rol", usuario->rol()}});
    });
}
