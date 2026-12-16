<?php
// Solicitudes de cambio de datos sensibles, cada una con la ficha de su funcionario.
final class RepositorioSolicitudes extends Repositorio
{
    private const SELECT = 'SELECT ' . RepositorioFuncionarios::COLUMNAS . ", s.id AS solicitud_id, s.campo, s.antes, s.nuevo, s.motivo,
        DATE_FORMAT(s.creado, '%d-%m-%Y %H:%i') AS fecha, s.estado FROM " . RepositorioFuncionarios::TABLAS . '
        JOIN solicitudes_cambio s ON s.funcionario_id = f.id ';

    /** @return SolicitudCambio[] */
    public function pendientes(): array
    {
        return array_map([$this, 'armar'], $this->bd->query(self::SELECT . "WHERE s.estado = 'Pendiente' ORDER BY s.creado, s.id")->fetchAll());
    }

    public function buscar(int $id): ?SolicitudCambio
    {
        $q = $this->bd->prepare(self::SELECT . 'WHERE s.id = ?');
        $q->execute([$id]);
        $fila = $q->fetch();
        return $fila ? $this->armar($fila) : null;
    }

    public function crear(SolicitudCambio $s): void
    {
        $this->bd->prepare('INSERT INTO solicitudes_cambio (funcionario_id, campo, antes, nuevo, motivo) VALUES (?, ?, ?, ?, ?)')
            ->execute([$s->funcionario->id, $s->campo, $s->antes, $s->nuevo, $s->motivo]);
    }

    public function guardarEstado(SolicitudCambio $s): void
    {
        $this->bd->prepare('UPDATE solicitudes_cambio SET estado = ? WHERE id = ?')->execute([$s->estado(), $s->id]);
    }

    private function armar(array $f): SolicitudCambio
    {
        return new SolicitudCambio($f['solicitud_id'], RepositorioFuncionarios::armar($f), $f['campo'], $f['antes'], $f['nuevo'],
            $f['motivo'], $f['fecha'], $f['estado']);
    }
}
