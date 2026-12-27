<?php
// Caja: cobrar pedidos y ver las ventas del dia. Cada Cajero ve sus ventas; el Administrador, las de todos.
final class ControladorCaja
{
    public function __construct(
        private RepositorioPedidos $pedidos,
        private RepositorioPagos $pagos,
        private RepositorioAuditoria $auditoria,
        private Autorizacion $autorizacion,
    ) {}

    public function ver(int $uid): array
    {
        $u = $this->autorizacion->caja($uid);
        return ['medios' => array_column(MedioPago::cases(), 'value'),
                'porCobrar' => array_map(fn(Pedido $p) => $this->cuenta($p), $this->pedidos->porCobrar()),
                'pagos' => $this->pagos->deHoy($u->cargo()->puedeVerAuditoria() ? null : $u->id)];
    }

    /** Devuelve el mensaje para la pantalla, con el vuelto si se paga en efectivo. */
    public function cobrar(int $uid, array $d): string
    {
        $cajero = $this->autorizacion->caja($uid);
        $medio = MedioPago::tryFrom((string) ($d['medio'] ?? '')) ?? throw new ErrorApi('Elija un medio de pago');
        $pedido = $this->pedidos->buscar((int) ($d['pedidoId'] ?? 0)) ?? throw new ErrorApi('El pedido no existe', 404);
        $recibido = filter_var($d['recibido'] ?? null, FILTER_VALIDATE_INT, ['options' => ['min_range' => 0, 'max_range' => 100000000]]);
        $pago = Pago::cobrar($pedido, $medio, $recibido === false ? null : $recibido);
        $this->pagos->transaccion(function () use ($pago, $cajero) {
            $this->pagos->crear($pago, $cajero);
            $this->auditoria->registrar($cajero, "Cobró el pedido {$pago->pedidoId} ({$this->pesos($pago->total)}, {$pago->medio->value})");
        });
        return "Pedido {$pago->pedidoId} cobrado: {$this->pesos($pago->total)}"
            . ($medio === MedioPago::Efectivo ? ". Vuelto: {$this->pesos($pago->vuelto())}" : '');
    }

    /** El pedido con sus precios, que en las otras pantallas no se muestran. */
    private function cuenta(Pedido $p): array
    {
        return ['items' => array_map(fn(ItemPedido $i) => $i->jsonSerialize() + ['subtotal' => $i->subtotal()], $p->items()), 'total' => $p->total()]
            + $p->jsonSerialize();
    }

    private function pesos(int $monto): string { return '$' . number_format($monto, 0, ',', '.'); }
}
