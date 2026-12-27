<?php
// Crea la base de datos, las tablas (esquema.sql) y los datos de ejemplo. Se puede repetir sin perder datos.
// Uso:  php php/instalar.php
final class Instalador
{
    private const USUARIOS_PRUEBA = [  // [usuario, clave, nombre, rol, ficha: [nombres, apellidos, rut, cargo] | null]
        ['personal', 'personal123', 'Administrador Bon Appetit', 'Personal', ['Administrador', 'Bon Appetit', '11111111-1', 'Administrador']],
        ['rrhh', 'rrhh12345', 'Personal de sala', 'Personal', ['Personal', 'de sala', '22222222-2', 'Garzón']],
        ['cocina', 'cocina123', 'Encargado de Cocina', 'Personal', ['Encargado', 'de Cocina', '33333333-3', 'Cocina']],
        ['caja', 'caja12345', 'Cajero de prueba', 'Personal', ['Cajero', 'de prueba', '55555555-5', 'Cajero']],
        ['cliente', 'cliente123', 'Cliente de prueba', 'Cliente', null],
    ];

    private PDO $bd;

    public function __construct(private array $config) {}

    public function correr(): void
    {
        $this->crearBase();
        $this->bd = Bd::conexion($this->config);
        $this->ejecutarSql('esquema.sql');
        $this->migrar();
        $this->crearUsuarios();

        if (!$this->bd->query('SELECT COUNT(*) FROM alergenos')->fetchColumn()) {
            $this->bd->exec("INSERT INTO alergenos (id, nombre) VALUES (1, 'Maní'), (2, 'Lácteos'), (3, 'Gluten'), (4, 'Mariscos'),
                             (5, 'Huevo'), (6, 'Pescado'), (7, 'Soya'), (8, 'Frutos secos')");
        }
        if (!$this->bd->query('SELECT COUNT(*) FROM locales')->fetchColumn()) {
            $this->ejecutarSql('datos.sql');  // la matriz plato x alergeno es de ejemplo: la debe validar Cocina
        }
        // Cada local tiene su carta; solo se reparte si aun no hay nada asignado.
        if (!$this->bd->query('SELECT COUNT(*) FROM plato_locales')->fetchColumn()) {
            $this->ejecutarSql('carta.sql');
        }
    }

    /** La base puede no existir todavia: se conecta sin elegirla. */
    private function crearBase(): void
    {
        $c = $this->config;
        $servidor = new PDO("mysql:host={$c['host']};port={$c['puerto']};charset=utf8mb4", $c['usuario'], $c['clave'],
            [PDO::ATTR_ERRMODE => PDO::ERRMODE_EXCEPTION]);
        $servidor->exec('CREATE DATABASE IF NOT EXISTS `' . str_replace('`', '', $c['nombre']) . '` CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci');
    }

    /** Ejecuta un archivo con varias sentencias; nextRowset hace que un error en la 2a o 3a tambien se lance. */
    private function ejecutarSql(string $archivo): void
    {
        $this->bd->setAttribute(PDO::ATTR_EMULATE_PREPARES, true);  // sin emulacion MySQL no acepta varias sentencias juntas
        $q = $this->bd->query(file_get_contents(__DIR__ . '/' . $archivo));
        while ($q->nextRowset()) {
        }
        $this->bd->setAttribute(PDO::ATTR_EMULATE_PREPARES, false);
    }

    /** Bases creadas con versiones anteriores: agrega las columnas nuevas una sola vez. */
    private function migrar(): void
    {
        foreach ([['platos', 'validado_por', 'INT NULL'], ['platos', 'validado_en', 'DATETIME NULL'], ['pedidos', 'cliente_id', 'INT NULL']] as [$tabla, $col, $tipo]) {
            $existe = $this->bd->prepare('SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = ? AND COLUMN_NAME = ?');
            $existe->execute([$tabla, $col]);
            if (!$existe->fetchColumn()) {
                $this->bd->exec("ALTER TABLE $tabla ADD COLUMN $col $tipo");
            }
        }
        // Estados viejos -> flujo nuevo (Preparacion, Cocinando, Listo).
        $this->bd->exec("UPDATE pedidos SET estado = 'Preparacion' WHERE estado IN ('Pendiente', 'EnPreparacion')");
        $this->bd->exec("UPDATE pedidos SET estado = 'Listo' WHERE estado IN ('Entregado', 'Pagado')");
    }

    /** Usuarios de prueba (solo los que faltan). */
    private function crearUsuarios(): void
    {
        $existe = $this->bd->prepare('SELECT id FROM usuarios WHERE usuario = ?');
        foreach (self::USUARIOS_PRUEBA as [$usuario, $clave, $nombre, $rol, $ficha]) {
            $existe->execute([$usuario]);
            if ($existe->fetch()) {
                continue;
            }
            $credencial = Credencial::nueva($clave);
            $this->bd->prepare('INSERT INTO usuarios (usuario, nombre, rol, sal, clave_hash) VALUES (?, ?, ?, ?, ?)')
                ->execute([$usuario, $nombre, $rol, $credencial->sal, $credencial->hash]);
            if ($ficha) {
                [$nombres, $apellidos, $rut, $cargo] = $ficha;
                $this->bd->prepare("INSERT INTO funcionarios (usuario_id, nombres, apellidos, rut, nacimiento, telefono, emergencia, genero, cargo)
                                    VALUES (?, ?, ?, ?, '1985-01-01', '+56 9 8123 4501', 'Contacto de prueba · +56 9 7001 2233', 'Prefiero no decirlo', ?)")
                    ->execute([(int) $this->bd->lastInsertId(), $nombres, $apellidos, $rut, $cargo]);
            }
        }
    }
}
