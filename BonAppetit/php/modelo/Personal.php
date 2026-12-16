<?php
// Usuario que trabaja en Bon Appetit: lo que puede hacer lo decide su Cargo.
final class Personal extends Usuario
{
    public function __construct(int $id, string $usuario, string $nombre, ?string $correo, private Cargo $cargo)
    {
        parent::__construct($id, $usuario, $nombre, $correo);
    }

    public function rol(): string { return 'Personal'; }
    public function cargo(): Cargo { return $this->cargo; }
    public function paginaInicio(): string { return $this->cargo->paginaInicio(); }

    public function resumen(): array
    {
        return parent::resumen() + ['nombre' => $this->nombre] + $this->cargo->permisos();
    }
}
