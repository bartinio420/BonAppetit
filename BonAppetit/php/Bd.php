<?php
// Conexion unica a MySQL (PDO). Todas las consultas usan parametros: nunca se arma SQL con datos del usuario.
final class Bd
{
    private static ?PDO $pdo = null;

    public static function conexion(array $c): PDO
    {
        return self::$pdo ??= new PDO(
            "mysql:host={$c['host']};port={$c['puerto']};dbname={$c['nombre']};charset=utf8mb4",
            $c['usuario'],
            $c['clave'],
            [
                PDO::ATTR_ERRMODE => PDO::ERRMODE_EXCEPTION,
                PDO::ATTR_DEFAULT_FETCH_MODE => PDO::FETCH_ASSOC,
                PDO::ATTR_EMULATE_PREPARES => false,
            ]
        );
    }
}
