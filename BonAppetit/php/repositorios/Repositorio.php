<?php
// Base de los repositorios: todo el SQL de una entidad vive en su repositorio, que recibe y devuelve objetos del modelo.
// Los controladores no tocan PDO.
abstract class Repositorio
{
    public function __construct(protected PDO $bd) {}

    /** Todo o nada. Los repositorios comparten la misma conexion, asi que cubre lo que otros repositorios hagan dentro. */
    public function transaccion(callable $accion): mixed
    {
        if ($this->bd->inTransaction()) {
            return $accion();  // ya hay una abierta (la abrio un controlador): se suma a ella
        }
        $this->bd->beginTransaction();
        try {
            $resultado = $accion();
            $this->bd->commit();
            return $resultado;
        } catch (Throwable $e) {
            $this->bd->rollBack();
            throw $e;
        }
    }
}
