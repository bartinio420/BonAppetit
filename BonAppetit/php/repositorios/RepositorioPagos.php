<?php
// Pagos de los pedidos: cada pedido se cobra una sola vez (pedido_id es UNIQUE).
final class RepositorioPagos extends Repositorio
{
    public function crear(Pago $p, Usuario $cajero): void
    {
        try {
            $this->bd->prepare('INSERT INTO pagos (pedido_id, cajero_id, total, medio, recibido) VALUES (?, ?, ?, ?, ?)')
                ->execute([$p->pedidoId, $cajero->id, $p->total, $p->medio->value, $p->recibido]);
        } catch (PDOException $e) {
            // 1062 = valor repetido: otro cajero lo cobro antes
            throw ($e->errorInfo[1] ?? 0) === 1062 ? new ErrorApi('Este pedido ya fue cobrado', 409) : $e;
        }
    }

    /** Pagos de hoy, de un cajero o de todos (null). @return Pago[] */
    public function deHoy(?int $cajeroId): array
    {
        $q = $this->bd->prepare("SELECT g.pedido_id, p.cliente, g.total, g.medio, g.recibido, u.nombre AS cajero, DATE_FORMAT(g.creado, '%H:%i') AS hora
                                 FROM pagos g JOIN pedidos p ON p.id = g.pedido_id JOIN usuarios u ON u.id = g.cajero_id
                                 WHERE g.creado >= CURDATE()" . ($cajeroId === null ? '' : ' AND g.cajero_id = ?') . ' ORDER BY g.id DESC');
        $q->execute($cajeroId === null ? [] : [$cajeroId]);
        return array_map(fn($f) => new Pago($f['pedido_id'], $f['cliente'], $f['total'], MedioPago::from($f['medio']), $f['recibido'],
            $f['cajero'], $f['hora']), $q->fetchAll());
    }
}
