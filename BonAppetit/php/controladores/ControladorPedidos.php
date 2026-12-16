<?php
// Pedidos: el personal los crea con el codigo del cliente, Cocina los avanza, el cliente solo ve los suyos.
final class ControladorPedidos
{
    public function __construct(
        private RepositorioPedidos $pedidos,
        private RepositorioPlatos $platos,
        private RepositorioUsuarios $usuarios,
        private Autorizacion $autorizacion,
    ) {}

    /** Todos los roles ven el flujo; un cliente solo los pedidos con su codigo. @return Pedido[] */
    public function listar(int $uid): array
    {
        $u = $this->autorizacion->activo($uid);
        return $this->pedidos->listar($u instanceof Cliente ? $u->id : null);
    }

    /** Platos que el personal puede poner en un pedido. */
    public function platos(int $uid): array
    {
        $this->autorizacion->pedidos($uid);
        return array_map(fn(Plato $p) => $p->resumen(), $this->platos->disponibles());
    }

    public function crear(int $uid, array $d): void
    {
        $this->autorizacion->pedidos($uid);
        $cliente = $this->usuarios->buscar((int) ($d['clienteId'] ?? 0));
        if (!$cliente instanceof Cliente) {
            throw new ErrorApi('No existe un cliente con ese código');
        }
        $pedido = new Pedido(0, $cliente->id, $cliente->nombre);
        foreach ((array) ($d['items'] ?? []) as $i) {
            $plato = $this->platos->buscarDisponible((int) ($i['platoId'] ?? 0))
                ?? throw new ErrorApi('Uno de los platos no existe o no está disponible');
            $pedido->agregarItem($plato, (int) ($i['cantidad'] ?? 0));
        }
        if (!$pedido->items()) {
            throw new ErrorApi('Agregue al menos un plato al pedido');
        }
        $this->pedidos->crear($pedido);
    }

    /** Solo Cocina: pasa el pedido a la fase siguiente. */
    public function avanzar(int $uid, array $d): void
    {
        $this->autorizacion->avance($uid);
        $pedido = $this->pedidos->buscar((int) ($d['pedidoId'] ?? 0)) ?? throw new ErrorApi('El pedido no existe', 404);
        $anterior = $pedido->estado();
        $pedido->avanzar();
        $this->pedidos->guardarEstado($pedido, $anterior);
    }
}
