<?php
// Error que el controlador quiere mostrarle al usuario (mensaje + codigo HTTP).
final class ErrorApi extends RuntimeException
{
    public function __construct(string $mensaje, public readonly int $http = 400)
    {
        parent::__construct($mensaje);
    }
}
