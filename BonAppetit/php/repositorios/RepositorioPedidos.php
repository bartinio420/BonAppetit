<?php
final class RepositorioPedidos extends Repositorio
{
    /** Los ultimos 200 pedidos, o solo los de un cliente. @return Pedido[] */
    public function listar(?int $clienteId = null): array
    {
        return $clienteId === null ? $this->leer('') : $this->leer('WHERE cliente_id = ?', [$clienteId]);
    }

    /** Los que todavia no tienen un pago, en cualquier fase. @return Pedido[] */
    public function porCobrar(): array
    {
        return $this->leer("WHERE estado <> 'Cancelado' AND NOT EXISTS (SELECT 1 FROM pagos g WHERE g.pedido_id = pedidos.id)");
    }

    public function buscar(int $id): ?Pedido
    {
        return $this->leer('WHERE id = ?', [$id])[0] ?? null;
    }

    /** Guarda el pedido nuevo con sus platos: todo o nada. */
    public function crear(Pedido $p): void
    {
        $this->transaccion(function () use ($p) {
            $this->bd->prepare('INSERT INTO pedidos (local_id, cliente, cliente_id, estado) VALUES ((SELECT MIN(id) FROM locales), ?, ?, ?)')
                ->execute([$p->cliente, $p->clienteId, $p->estado()->value]);
            $pedidoId = (int) $this->bd->lastInsertId();
            $ins = $this->bd->prepare('INSERT INTO pedido_items (pedido_id, plato_id, cantidad, precio_unitario) VALUES (?, ?, ?, ?)');
            foreach ($p->items() as $i) {
                $ins->execute([$pedidoId, $i->platoId, $i->cantidad, $i->precioUnitario]);
            }
        });
    }

    /** "AND estado = ?" evita saltarse una fase si dos personas pulsan a la vez. */
    public function guardarEstado(Pedido $p, EstadoPedido $anterior): void
    {
        $this->bd->prepare('UPDATE pedidos SET estado = ? WHERE id = ? AND estado = ?')->execute([$p->estado()->value, $p->id, $anterior->value]);
    }

    /** @return Pedido[] */
    private function leer(string $donde, array $valores = []): array
    {
        $q = $this->bd->prepare("SELECT id, cliente, cliente_id, estado, creado FROM pedidos $donde ORDER BY id DESC LIMIT 200");
        $q->execute($valores);
        $filas = $q->fetchAll();
        if (!$filas) {
            return [];
        }
        $marcas = implode(',', array_fill(0, count($filas), '?'));
        $q = $this->bd->prepare("SELECT i.pedido_id, i.plato_id, p.nombre, i.cantidad, i.precio_unitario
                                 FROM pedido_items i JOIN platos p ON p.id = i.plato_id WHERE i.pedido_id IN ($marcas) ORDER BY i.id");
        $q->execute(array_column($filas, 'id'));
        $items = [];
        foreach ($q as $i) {
            $items[$i['pedido_id']][] = new ItemPedido($i['plato_id'], $i['nombre'], $i['cantidad'], $i['precio_unitario']);
        }
        return array_map(fn($f) => new Pedido($f['id'], $f['cliente_id'], $f['cliente'], EstadoPedido::from($f['estado']), $f['creado'],
            $items[$f['id']] ?? []), $filas);
    }
}
