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
    disponible  TINYINT(1) NOT NULL DEFAULT 1,
    validado_por INT NULL,  -- usuario de Cocina que valido sus alergenos; NULL = sin validar
    validado_en  DATETIME NULL
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS pedidos (
    id       INT AUTO_INCREMENT PRIMARY KEY,
    local_id INT NOT NULL,
    mesa_id  INT NULL,
    cliente  VARCHAR(60) NOT NULL DEFAULT '',
    cliente_id INT NULL,  -- codigo del cliente (usuarios.id) que el personal escribe al crear el pedido
    estado   VARCHAR(20) NOT NULL DEFAULT 'Preparacion',  -- Preparacion -> Cocinando -> Listo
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
CREATE TABLE IF NOT EXISTS funcionarios (
    id         INT AUTO_INCREMENT PRIMARY KEY,
    usuario_id INT NOT NULL UNIQUE,
    nombres    VARCHAR(60) NOT NULL,
    apellidos  VARCHAR(60) NOT NULL,
    rut        VARCHAR(12) NOT NULL UNIQUE,
    nacimiento DATE NOT NULL,
    telefono   VARCHAR(20) NOT NULL,
    emergencia VARCHAR(120) NOT NULL,
    genero     VARCHAR(30) NOT NULL,
    cargo      VARCHAR(30) NOT NULL,
    activo     TINYINT(1) NOT NULL DEFAULT 1,
    FOREIGN KEY (usuario_id) REFERENCES usuarios(id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS solicitudes_cambio (
    id             INT AUTO_INCREMENT PRIMARY KEY,
    funcionario_id INT NOT NULL,
    campo          VARCHAR(20) NOT NULL,
    antes          VARCHAR(80) NOT NULL,
    nuevo          VARCHAR(80) NOT NULL,
    motivo         VARCHAR(200) NOT NULL,
    estado         VARCHAR(12) NOT NULL DEFAULT 'Pendiente',
    creado         DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (funcionario_id) REFERENCES funcionarios(id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS plato_locales (
    plato_id INT NOT NULL,
    local_id INT NOT NULL,
    PRIMARY KEY (plato_id, local_id),
    FOREIGN KEY (plato_id) REFERENCES platos(id) ON DELETE CASCADE,
    FOREIGN KEY (local_id) REFERENCES locales(id) ON DELETE CASCADE
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS auditoria (
    id         INT AUTO_INCREMENT PRIMARY KEY,
    usuario_id INT NULL,
    accion     VARCHAR(300) NOT NULL,
    creado     DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (usuario_id) REFERENCES usuarios(id) ON DELETE SET NULL
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS pagos (
    id        INT AUTO_INCREMENT PRIMARY KEY,
    pedido_id INT NOT NULL UNIQUE,  -- un pedido se cobra una sola vez
    cajero_id INT NOT NULL,
    total     INT NOT NULL,
    medio     VARCHAR(20) NOT NULL,  -- Efectivo, Débito, Crédito, Transferencia
    recibido  INT NULL,  -- solo en efectivo
    creado    DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (pedido_id) REFERENCES pedidos(id),
    FOREIGN KEY (cajero_id) REFERENCES usuarios(id)
) ENGINE=InnoDB;
