<?php
// Alergeno que puede tener un plato o declarar un cliente.
final class Alergeno
{
    public function __construct(public readonly int $id, public readonly string $nombre) {}
}
