<?php
// Cuenta de acceso (clase abstracta): siempre es un Cliente o alguien del Personal, y cada uno responde distinto.
abstract class Usuario
{
    public function __construct(
        public readonly int $id,          // 0 = todavia no guardada
        public readonly string $usuario,  // el RUT con el que entra
        public readonly string $nombre,
        public readonly ?string $correo,
    ) {}

    abstract public function rol(): string;
    abstract public function paginaInicio(): string;

    /** Solo el personal tiene cargo. */
    public function cargo(): ?Cargo
    {
        return null;
    }

    /** Lo que el navegador necesita para armar el menu lateral. Los permisos reales los revisa Autorizacion en cada accion. */
    public function resumen(): array
    {
        return ['id' => $this->id, 'rol' => $this->rol()];
    }
}
