#pragma once
#include <string>
#include <vector>

// Datos para conectarse al servidor MySQL.
struct ConfiguracionBd {
    std::string host = "127.0.0.1";
    std::string usuario = "root";
    std::string clave;
    std::string nombre = "bonappetit";
    unsigned int puerto = 3306;
};

// Unica conexion a la base de datos MySQL (patron Singleton).
// El resto del programa nunca toca la libreria de MySQL directo: usa esta clase y Consulta.
class BaseDatos {
public:
    static BaseDatos& instancia();

    void abrir(const ConfiguracionBd& config);  // crea la base de datos si no existe
    void crearTablas();          // crea el esquema si no existe
    void cargarDatosIniciales(); // menu, locales, mesas y usuarios de ejemplo (solo si esta vacia)

    void ejecutar(const std::string& sql);  // acepta varias sentencias separadas por ;
    int ultimoId() const;
    std::string escapar(const std::string& texto) const;
    void* conexion() const { return conexion_; }  // MYSQL*, void* para no incluir mysql.h aca

    BaseDatos(const BaseDatos&) = delete;
    BaseDatos& operator=(const BaseDatos&) = delete;

private:
    BaseDatos() = default;
    ~BaseDatos();
    void* conexion_ = nullptr;
};

// Consulta con parametros. El destructor libera el resultado (RAII).
// Uso:  Consulta c("SELECT nombre FROM platos WHERE id = ?");
//       c.enlazar(1, id);
//       while (c.siguiente()) { ... c.texto(0) ... }
class Consulta {
public:
    explicit Consulta(std::string sql);
    ~Consulta();
    Consulta(const Consulta&) = delete;
    Consulta& operator=(const Consulta&) = delete;

    Consulta& enlazar(int posicion, int valor);
    Consulta& enlazar(int posicion, const std::string& valor);
    Consulta& enlazarNulo(int posicion);

    bool siguiente();  // true mientras queden filas
    void ejecutar();   // para INSERT / UPDATE / DELETE

    int entero(int columna) const;
    std::string texto(int columna) const;

private:
    void correr();

    std::string sql_;
    std::vector<std::string> parametros_;
    bool corrida_ = false;
    void* resultado_ = nullptr;  // MYSQL_RES*
    char** fila_ = nullptr;      // MYSQL_ROW
};
