<?php
// Datos para exportar a Excel / PDF. Solo el Administrador; el archivo lo arma el navegador con estas filas.
final class ControladorExportar
{
    public function __construct(private RepositorioReportes $reportes, private Autorizacion $autorizacion) {}

    public function datos(int $uid, string $tipo): array
    {
        $this->autorizacion->exportacion($uid);
        $r = $this->reportes->generar($tipo) ?? throw new ErrorApi('Tipo de datos no válido');
        return ['titulo' => $r->titulo, 'columnas' => $r->columnas, 'filas' => $r->filas];
    }
}
