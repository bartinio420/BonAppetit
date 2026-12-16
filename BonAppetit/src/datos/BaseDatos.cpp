#include "BaseDatos.h"

#include <cstdlib>
#include <stdexcept>

#ifdef _WIN32
#include <winsock2.h>  // mysql.h usa SOCKET
#endif
#include <mysql.h>

namespace {
MYSQL* mysql(void* conexion) { return static_cast<MYSQL*>(conexion); }

std::runtime_error errorSql(void* conexion) {
    return std::runtime_error(std::string("Error SQL: ") + mysql_error(mysql(conexion)));
}
}  // namespace

BaseDatos& BaseDatos::instancia() {
    static BaseDatos unica;
    return unica;
}

BaseDatos::~BaseDatos() {
    if (conexion_) mysql_close(mysql(conexion_));
}

void BaseDatos::abrir(const ConfiguracionBd& config) {
    MYSQL* c = mysql_init(nullptr);
    if (!c) throw std::runtime_error("No se pudo iniciar la libreria de MySQL");
    mysql_options(c, MYSQL_SET_CHARSET_NAME, "utf8mb4");

    // shortcut: no se reconecta sola si MySQL se reinicia o corta la conexion; hay que reabrir el programa.
    // La base y las tablas las crea PHP (php/instalar.php), aqui solo se conecta.
    if (!mysql_real_connect(c, config.host.c_str(), config.usuario.c_str(), config.clave.c_str(),
                            config.nombre.c_str(), config.puerto, nullptr, 0)) {
        std::string mensaje = mysql_error(c);
        mysql_close(c);
        throw std::runtime_error("No se pudo conectar a MySQL en " + config.host + ":" +
                                 std::to_string(config.puerto) + " (" + mensaje + ")");
    }
    conexion_ = c;
}

std::string BaseDatos::escapar(const std::string& texto) const {
    std::string salida(texto.size() * 2 + 1, '\0');
    unsigned long largo = mysql_real_escape_string(mysql(conexion_), &salida[0], texto.c_str(),
                                                   static_cast<unsigned long>(texto.size()));
    salida.resize(largo);
    return salida;
}

// ---------------------------------------------------------------- Consulta

Consulta::Consulta(std::string sql) : sql_(std::move(sql)) {}

Consulta::~Consulta() {
    if (resultado_) mysql_free_result(static_cast<MYSQL_RES*>(resultado_));
}

namespace {
void poner(std::vector<std::string>& parametros, int posicion, std::string valor) {
    if (posicion < 1) throw std::logic_error("Posicion de parametro invalida");
    if (parametros.size() < static_cast<size_t>(posicion)) parametros.resize(posicion);
    parametros[posicion - 1] = std::move(valor);
}
}  // namespace

Consulta& Consulta::enlazar(int posicion, int valor) {
    poner(parametros_, posicion, std::to_string(valor));  // sin comillas: sirve tambien para LIMIT ?
    return *this;
}

Consulta& Consulta::enlazar(int posicion, const std::string& valor) {
    poner(parametros_, posicion, "'" + BaseDatos::instancia().escapar(valor) + "'");
    return *this;
}

Consulta& Consulta::enlazarNulo(int posicion) {
    poner(parametros_, posicion, "NULL");
    return *this;
}

// Reemplaza cada ? por su parametro ya escapado y manda la sentencia.
// shortcut: un ? dentro de un literal del SQL tambien se reemplaza; ninguna consulta del proyecto lo usa.
void Consulta::correr() {
    std::string sql;
    size_t siguienteParametro = 0;
    for (char caracter : sql_) {
        if (caracter != '?') {
            sql += caracter;
            continue;
        }
        if (siguienteParametro >= parametros_.size() || parametros_[siguienteParametro].empty())
            throw std::logic_error("Falta enlazar el parametro " + std::to_string(siguienteParametro + 1));
        sql += parametros_[siguienteParametro++];
    }

    void* bd = BaseDatos::instancia().conexion();
    if (mysql_query(mysql(bd), sql.c_str()) != 0) throw errorSql(bd);
    resultado_ = mysql_store_result(mysql(bd));
    if (!resultado_ && mysql_field_count(mysql(bd)) != 0) throw errorSql(bd);
    corrida_ = true;
}

bool Consulta::siguiente() {
    if (!corrida_) correr();
    if (!resultado_) return false;
    fila_ = mysql_fetch_row(static_cast<MYSQL_RES*>(resultado_));
    return fila_ != nullptr;
}

void Consulta::ejecutar() { correr(); }

int Consulta::entero(int columna) const {
    return fila_ && fila_[columna] ? std::atoi(fila_[columna]) : 0;
}

std::string Consulta::texto(int columna) const {
    return fila_ && fila_[columna] ? fila_[columna] : "";
}
