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
    if (!mysql_real_connect(c, config.host.c_str(), config.usuario.c_str(), config.clave.c_str(),
                            nullptr, config.puerto, nullptr, CLIENT_MULTI_STATEMENTS)) {
        std::string mensaje = mysql_error(c);
        mysql_close(c);
        throw std::runtime_error("No se pudo conectar a MySQL en " + config.host + ":" +
                                 std::to_string(config.puerto) + " (" + mensaje + ")");
    }
    conexion_ = c;

    ejecutar("CREATE DATABASE IF NOT EXISTS `" + config.nombre +
             "` CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci");
    if (mysql_select_db(c, config.nombre.c_str()) != 0) throw errorSql(conexion_);
}

void BaseDatos::ejecutar(const std::string& sql) {
    MYSQL* c = mysql(conexion_);
    if (mysql_query(c, sql.c_str()) != 0) throw errorSql(conexion_);
    // Con varias sentencias hay que consumir todos los resultados; un error en la 2a llega aca.
    int estado;
    do {
        if (MYSQL_RES* resultado = mysql_store_result(c)) mysql_free_result(resultado);
        estado = mysql_next_result(c);
        if (estado > 0) throw errorSql(conexion_);
    } while (estado == 0);
}

int BaseDatos::ultimoId() const { return static_cast<int>(mysql_insert_id(mysql(conexion_))); }

std::string BaseDatos::escapar(const std::string& texto) const {
    std::string salida(texto.size() * 2 + 1, '\0');
    unsigned long largo = mysql_real_escape_string(mysql(conexion_), &salida[0], texto.c_str(),
                                                   static_cast<unsigned long>(texto.size()));
    salida.resize(largo);
    return salida;
}

void BaseDatos::crearTablas() {
    ejecutar(R"sql(
        CREATE TABLE IF NOT EXISTS locales (
            id        INT AUTO_INCREMENT PRIMARY KEY,
            nombre    VARCHAR(100) NOT NULL,
            tipo      VARCHAR(20)  NOT NULL,
            direccion VARCHAR(150) NOT NULL
        ) ENGINE=InnoDB;
        CREATE TABLE IF NOT EXISTS mesas (
            id        INT AUTO_INCREMENT PRIMARY KEY,
            local_id  INT NOT NULL,
            numero    INT NOT NULL,
            capacidad INT NOT NULL,
            estado    VARCHAR(20) NOT NULL DEFAULT 'Libre',
            FOREIGN KEY (local_id) REFERENCES locales(id)
        ) ENGINE=InnoDB;
        CREATE TABLE IF NOT EXISTS platos (
            id          INT AUTO_INCREMENT PRIMARY KEY,
            nombre      VARCHAR(60)  NOT NULL,
            descripcion VARCHAR(120) NOT NULL DEFAULT '',
            categoria   VARCHAR(20)  NOT NULL,
            precio      INT NOT NULL,
            vegetariano TINYINT(1) NOT NULL DEFAULT 0,
            sin_gluten  TINYINT(1) NOT NULL DEFAULT 0,
            picante     INT NOT NULL DEFAULT 0,
            disponible  TINYINT(1) NOT NULL DEFAULT 1
        ) ENGINE=InnoDB;
        CREATE TABLE IF NOT EXISTS pedidos (
            id       INT AUTO_INCREMENT PRIMARY KEY,
            local_id INT NOT NULL,
            mesa_id  INT NULL,
            cliente  VARCHAR(60) NOT NULL DEFAULT '',
            estado   VARCHAR(20) NOT NULL DEFAULT 'Pendiente',
            creado   DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
            FOREIGN KEY (local_id) REFERENCES locales(id),
            FOREIGN KEY (mesa_id) REFERENCES mesas(id)
        ) ENGINE=InnoDB;
        CREATE TABLE IF NOT EXISTS pedido_items (
            id              INT AUTO_INCREMENT PRIMARY KEY,
            pedido_id       INT NOT NULL,
            plato_id        INT NOT NULL,
            cantidad        INT NOT NULL,
            precio_unitario INT NOT NULL,
            nota            VARCHAR(120) NOT NULL DEFAULT '',
            FOREIGN KEY (pedido_id) REFERENCES pedidos(id) ON DELETE CASCADE,
            FOREIGN KEY (plato_id) REFERENCES platos(id)
        ) ENGINE=InnoDB;
        CREATE TABLE IF NOT EXISTS usuarios (
            id         INT AUTO_INCREMENT PRIMARY KEY,
            usuario    VARCHAR(40) NOT NULL UNIQUE,
            nombre     VARCHAR(80) NOT NULL,
            correo     VARCHAR(120) NULL UNIQUE,
            consentimiento DATETIME NULL,  -- cuando acepto el uso de sus datos (alergias)
            rol        VARCHAR(20) NOT NULL,
            sal        CHAR(32) NOT NULL,
            clave_hash CHAR(64) NOT NULL
        ) ENGINE=InnoDB;
        CREATE TABLE IF NOT EXISTS alergenos (
            id     INT AUTO_INCREMENT PRIMARY KEY,
            nombre VARCHAR(40) NOT NULL UNIQUE
        ) ENGINE=InnoDB;
        CREATE TABLE IF NOT EXISTS plato_alergenos (
            plato_id    INT NOT NULL,
            alergeno_id INT NOT NULL,
            PRIMARY KEY (plato_id, alergeno_id),
            FOREIGN KEY (plato_id) REFERENCES platos(id) ON DELETE CASCADE,
            FOREIGN KEY (alergeno_id) REFERENCES alergenos(id)
        ) ENGINE=InnoDB;
        CREATE TABLE IF NOT EXISTS usuario_alergias (
            usuario_id  INT NOT NULL,
            alergeno_id INT NOT NULL,
            PRIMARY KEY (usuario_id, alergeno_id),
            FOREIGN KEY (usuario_id) REFERENCES usuarios(id) ON DELETE CASCADE,
            FOREIGN KEY (alergeno_id) REFERENCES alergenos(id)
        ) ENGINE=InnoDB;
        CREATE TABLE IF NOT EXISTS usuario_preferencias (
            usuario_id     INT PRIMARY KEY,
            vegetariano    TINYINT(1) NOT NULL DEFAULT 0,
            sin_gluten     TINYINT(1) NOT NULL DEFAULT 0,
            picante_maximo INT NOT NULL DEFAULT 3,
            presupuesto    INT NOT NULL DEFAULT 0,
            FOREIGN KEY (usuario_id) REFERENCES usuarios(id) ON DELETE CASCADE
        ) ENGINE=InnoDB;
        CREATE TABLE IF NOT EXISTS valoraciones (
            id           INT AUTO_INCREMENT PRIMARY KEY,
            usuario_id   INT NOT NULL,
            plato_id     INT NOT NULL,
            calificacion TINYINT NOT NULL,
            comentario   VARCHAR(500) NOT NULL DEFAULT '',
            creado       DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
            UNIQUE (usuario_id, plato_id),
            FOREIGN KEY (usuario_id) REFERENCES usuarios(id) ON DELETE CASCADE,
            FOREIGN KEY (plato_id) REFERENCES platos(id) ON DELETE CASCADE
        ) ENGINE=InnoDB;
        CREATE TABLE IF NOT EXISTS modelo_ia (
            id        TINYINT PRIMARY KEY,
            datos     LONGTEXT NOT NULL,
            entrenado DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP
        ) ENGINE=InnoDB;
    )sql");
}

void BaseDatos::cargarDatosIniciales() {
    Consulta hayUsuarios("SELECT COUNT(*) FROM usuarios");
    hayUsuarios.siguiente();
    if (hayUsuarios.entero(0) == 0) {
        // La clave se guarda como SHA-256(sal + clave). En MySQL un VALUES puede usar la columna sal ya puesta.
        ejecutar(R"sql(
            INSERT INTO usuarios (usuario, nombre, rol, sal, clave_hash) VALUES
                ('personal', 'Personal Bon Appetit', 'Personal', MD5(RAND()), SHA2(CONCAT(sal, 'personal123'), 256)),
                ('cliente', 'Cliente de prueba', 'Cliente', MD5(RAND()), SHA2(CONCAT(sal, 'cliente123'), 256));
        )sql");
    }

    Consulta hayAlergenos("SELECT COUNT(*) FROM alergenos");
    hayAlergenos.siguiente();
    if (hayAlergenos.entero(0) == 0) {
        ejecutar("INSERT INTO alergenos (id, nombre) VALUES (1, 'Maní'), (2, 'Lácteos'), (3, 'Gluten'), "
                 "(4, 'Mariscos'), (5, 'Huevo'), (6, 'Pescado'), (7, 'Soya'), (8, 'Frutos secos')");
    }

    Consulta hayLocales("SELECT COUNT(*) FROM locales");
    hayLocales.siguiente();
    if (hayLocales.entero(0) > 0) return;

    ejecutar(R"sql(
        INSERT INTO locales (nombre, tipo, direccion) VALUES
            ('Bon Appetit Centro', 'Restaurante', 'Baquedano 1020, Iquique'),
            ('Bon Appetit Cavancha', 'Food truck', 'Playa Cavancha, Iquique');

        INSERT INTO mesas (local_id, numero, capacidad) VALUES
            (1, 1, 2), (1, 2, 2), (1, 3, 4), (1, 4, 4),
            (1, 5, 4), (1, 6, 6), (1, 7, 6), (1, 8, 8);

        INSERT INTO platos (nombre, descripcion, categoria, precio, vegetariano, sin_gluten, picante) VALUES
            ('Empanadas de queso', 'Tres empanadas fritas de queso', 'Entrada', 4500, 1, 0, 0),
            ('Ceviche de reineta', 'Con cebolla morada, cilantro y ají', 'Entrada', 7900, 0, 1, 2),
            ('Ensalada chilena', 'Tomate, cebolla y cilantro', 'Entrada', 3500, 1, 1, 0),
            ('Lomo a lo pobre', 'Lomo, papas fritas, cebolla y huevo', 'Fondo', 12900, 0, 1, 0),
            ('Pastel de choclo', 'Receta de la casa, al horno', 'Fondo', 9800, 0, 1, 0),
            ('Hamburguesa Bon Appetit', 'Carne de vacuno, queso y salsa de la casa', 'Fondo', 8900, 0, 0, 1),
            ('Completo italiano', 'Palta, tomate y mayonesa', 'Fondo', 3900, 0, 0, 0),
            ('Tacos de porotos negros', 'Con pebre picante y palta', 'Fondo', 7500, 1, 1, 3),
            ('Risotto de champiñones', 'Arroz cremoso con champiñones', 'Fondo', 9200, 1, 1, 0),
            ('Leche asada', 'Postre tradicional', 'Postre', 3200, 1, 1, 0),
            ('Brownie con helado', 'Brownie tibio con helado de vainilla', 'Postre', 4200, 1, 0, 0),
            ('Jugo natural', 'Mango, frutilla o maracuyá', 'Bebida', 2800, 1, 1, 0),
            ('Limonada menta jengibre', 'Vaso de 500 cc', 'Bebida', 2900, 1, 1, 0),
            ('Bebida en lata', '350 cc', 'Bebida', 1800, 1, 1, 0);

        -- Matriz de ejemplo: debe validarla el Encargado de Cocina antes de usarse con clientes reales.
        INSERT INTO plato_alergenos (plato_id, alergeno_id) VALUES
            (1, 2), (1, 3), (2, 6), (4, 5), (5, 2), (5, 5), (6, 2), (6, 3), (6, 5), (7, 3), (7, 5),
            (8, 7), (9, 2), (10, 2), (10, 5), (11, 2), (11, 3), (11, 5), (11, 8);
    )sql");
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
