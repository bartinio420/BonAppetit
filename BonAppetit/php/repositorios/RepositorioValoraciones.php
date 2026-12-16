<?php
final class RepositorioValoraciones extends Repositorio
{
    // Solo platos de un pedido de este cliente que ya esta Listo, con su nota si la tiene.
    private const SELECT = 'SELECT ' . RepositorioPlatos::COLUMNAS . ', v.calificacion, v.comentario FROM ' . RepositorioPlatos::TABLAS . "
        LEFT JOIN valoraciones v ON v.plato_id = p.id AND v.usuario_id = ?
        WHERE p.id IN (SELECT i.plato_id FROM pedido_items i JOIN pedidos o ON o.id = i.pedido_id WHERE o.cliente_id = ? AND o.estado = 'Listo') ";

    /** Los platos que el cliente ya recibio; los calificados van primero. @return Valoracion[] */
    public function listar(int $clienteId): array
    {
        return $this->leer($clienteId, 'ORDER BY v.calificacion IS NULL, v.creado DESC, p.categoria, p.nombre');
    }

    /** null si el cliente no ha recibido ese plato (o si el plato no existe). */
    public function buscar(int $clienteId, int $platoId): ?Valoracion
    {
        return $this->leer($clienteId, 'AND p.id = ?', [$platoId])[0] ?? null;
    }

    /** Una valoracion por cliente y plato: si vuelve a calificar, se actualiza. */
    public function guardar(Valoracion $v): void
    {
        $this->bd->prepare('INSERT INTO valoraciones (usuario_id, plato_id, calificacion, comentario) VALUES (?, ?, ?, ?)
                            ON DUPLICATE KEY UPDATE calificacion = VALUES(calificacion), comentario = VALUES(comentario),
                                creado = CURRENT_TIMESTAMP')
            ->execute([$v->clienteId, $v->plato->id, $v->calificacion(), $v->comentario()]);
    }

    /** @return Valoracion[] */
    private function leer(int $clienteId, string $resto, array $valores = []): array
    {
        $q = $this->bd->prepare(self::SELECT . $resto);
        $q->execute([$clienteId, $clienteId, ...$valores]);
        return array_map(fn($f) => new Valoracion($clienteId, RepositorioPlatos::armar($f), $f['calificacion'], $f['comentario']), $q->fetchAll());
    }
}
