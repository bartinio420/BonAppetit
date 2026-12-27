<?php
// Cobro de un pedido. Guarda el total del momento; el monto recibido solo existe si se paga en efectivo.
final class Pago implements JsonSerializable
{
    public function __construct(
        public readonly int $pedidoId,
        public readonly string $cliente,
        public readonly int $total,
        public readonly MedioPago $medio,
        public readonly ?int $recibido = null,
        public readonly string $cajero = '',
        public readonly string $hora = '',
    ) {}

    /** Cobra el pedido completo. En efectivo lo recibido debe alcanzar. */
    public static function cobrar(Pedido $pedido, MedioPago $medio, ?int $recibido): self
    {
        if ($pedido->estado() === EstadoPedido::Cancelado) {
            throw new ErrorApi('Un pedido cancelado no se cobra', 409);
        }
        $total = $pedido->total();
        if ($medio !== MedioPago::Efectivo) {
            $recibido = null;
        } elseif ($recibido === null || $recibido < $total) {
            throw new ErrorApi('El monto recibido no alcanza para pagar el pedido');
        }
        return new self($pedido->id, $pedido->cliente, $total, $medio, $recibido);
    }

    public function vuelto(): int { return $this->recibido === null ? 0 : $this->recibido - $this->total; }

    public function jsonSerialize(): array
    {
        return ['pedido' => $this->pedidoId, 'cliente' => $this->cliente, 'total' => $this->total,
            'medio' => $this->medio->value, 'cajero' => $this->cajero, 'hora' => $this->hora];
    }
}
