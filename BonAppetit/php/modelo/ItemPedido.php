<?php
// Un plato dentro de un pedido. Guarda el precio del momento: si despues cambia la carta, el pedido no cambia.
final class ItemPedido implements JsonSerializable
{
    public function __construct(
        public readonly int $platoId,
        public readonly string $nombrePlato,
        public readonly int $cantidad,
        public readonly int $precioUnitario,
    ) {}

    public function subtotal(): int { return $this->cantidad * $this->precioUnitario; }

    public function jsonSerialize(): array
    {
        return ['plato_id' => $this->platoId, 'nombre' => $this->nombrePlato, 'cantidad' => $this->cantidad];
    }
}
