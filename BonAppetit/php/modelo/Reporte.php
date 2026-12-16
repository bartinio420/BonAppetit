<?php
// Datos para exportar. El archivo (Excel o PDF) lo arma el navegador con estas filas.
final class Reporte
{
    /** @param string[] $columnas @param array[] $filas */
    public function __construct(
        public readonly string $titulo,
        public readonly array $columnas,
        public readonly array $filas,
    ) {}
}
