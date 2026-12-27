<?php
// Pedido de un cliente: sus platos y la fase en que va (Preparacion -> Cocinando -> Listo).
final class Pedido implements JsonSerializable
{
    /** @param ItemPedido[] $items */
    public function __construct(
        public readonly int $id,          // 0 = todavia no guardado
        public readonly ?int $clienteId,  // null en los pedidos anteriores al codigo de cliente
        public readonly string $cliente,
        private EstadoPedido $estado = EstadoPedido::Preparacion,
        public readonly string $creado = '',
        private array $items = [],
    ) {}

    /** Si el mismo plato viene dos veces, vale la ultima cantidad. */
    public function agregarItem(Plato $plato, int $cantidad): void
    {
        if ($cantidad < 1 || $cantidad > 20) {
            throw new ErrorApi('La cantidad de cada plato debe ser de 1 a 20');
        }
        $this->items[$plato->id] = new ItemPedido($plato->id, $plato->nombre, $cantidad, $plato->precio);
    }

    /** Pasa a la fase siguiente. */
    public function avanzar(): void
    {
        $this->estado = $this->estado->siguiente() ?? throw new ErrorApi('El pedido ya está listo', 409);
    }

    public function estado(): EstadoPedido { return $this->estado; }

    /** @return ItemPedido[] */
    public function items(): array { return $this->items; }

    public function total(): int { return array_sum(array_map(fn(ItemPedido $i) => $i->subtotal(), $this->items)); }

    public function jsonSerialize(): array
    {
        return ['id' => $this->id, 'cliente' => $this->cliente, 'cliente_id' => $this->clienteId,
            'estado' => $this->estado->value, 'creado' => $this->creado, 'items' => array_values($this->items)];
    }
}
