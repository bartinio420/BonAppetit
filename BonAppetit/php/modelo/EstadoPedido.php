<?php
// Fases de un pedido. El valor es el texto que se guarda en la base de datos.
enum EstadoPedido: string
{
    case Preparacion = 'Preparacion';
    case Cocinando = 'Cocinando';
    case Listo = 'Listo';
    case Cancelado = 'Cancelado';  // de versiones anteriores: se puede leer, pero ya no avanza

    /** Fase que viene despues, o null si el pedido ya no avanza. */
    public function siguiente(): ?self
    {
        return match ($this) {
            self::Preparacion => self::Cocinando,
            self::Cocinando => self::Listo,
            default => null,
        };
    }
}
