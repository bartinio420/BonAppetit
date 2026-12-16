<?php
// Una linea de la auditoria: quien hizo que y cuando. Es de solo lectura.
final class RegistroAuditoria
{
    public function __construct(
        public readonly string $fecha,
        public readonly string $usuario,
        public readonly string $accion,
    ) {}
}
