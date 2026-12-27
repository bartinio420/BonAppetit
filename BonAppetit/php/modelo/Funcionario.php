<?php
// Ficha de un funcionario. Sus datos sensibles solo cambian con una SolicitudCambio aprobada.
final class Funcionario implements JsonSerializable
{
    /** Datos sensibles. Tambien son los nombres de sus columnas. */
    public const CAMPOS_CAMBIABLES = ['nombres', 'apellidos', 'genero', 'rut'];

    public function __construct(
        public readonly int $id,         // 0 = todavia no guardado
        public readonly int $usuarioId,  // su cuenta de acceso
        private string $nombres,
        private string $apellidos,
        private string $rut,
        public readonly string $nacimiento,
        public readonly string $telefono,
        public readonly string $emergencia,
        private string $genero,
        public readonly string $correo,
        public readonly Cargo $cargo,
        private bool $activo = true,
        public readonly string $usuario = '',  // con lo que entra: su RUT, salvo las cuentas de prueba
    ) {}

    public function nombreCompleto(): string
    {
        return $this->nombres . ' ' . $this->apellidos;
    }

    /** Valor actual de un dato sensible. */
    public function dato(string $campo): string
    {
        $this->exigirCambiable($campo);
        return $this->$campo;
    }

    public function solicitarCambio(string $campo, string $nuevo, string $motivo): SolicitudCambio
    {
        $antes = $this->dato($campo);
        if ($antes === $nuevo) {
            throw new ErrorApi('El dato nuevo es igual al actual');
        }
        return new SolicitudCambio(0, $this, $campo, $antes, $nuevo, $motivo);
    }

    /** Lo llama SolicitudCambio al aprobarse. */
    public function cambiar(string $campo, string $nuevo): void
    {
        $this->exigirCambiable($campo);
        $this->$campo = $nuevo;
    }

    public function estaActivo(): bool
    {
        return $this->activo;
    }

    public function activar(): void
    {
        $this->activo = true;
    }

    /** Siempre debe quedar al menos un administrador activo, o nadie podria volver a administrar el sistema. */
    public function desactivar(Usuario $actor, int $administradoresActivos): void
    {
        if ($this->usuarioId === $actor->id) {
            throw new ErrorApi('No puede desactivar su propia cuenta', 403);
        }
        if ($this->activo && $this->cargo instanceof Administrador && $administradoresActivos <= 1) {
            throw new ErrorApi('Debe quedar al menos un administrador activo', 409);
        }
        $this->activo = false;
    }

    public function jsonSerialize(): array
    {
        return ['id' => $this->id, 'nombres' => $this->nombres, 'apellidos' => $this->apellidos, 'rut' => $this->rut,
                'nacimiento' => $this->nacimiento, 'telefono' => $this->telefono, 'emergencia' => $this->emergencia,
                'genero' => $this->genero, 'correo' => $this->correo, 'cargo' => $this->cargo->nombre(), 'activo' => $this->activo,
                'usuario' => $this->usuario];
    }

    private function exigirCambiable(string $campo): void
    {
        if (!in_array($campo, self::CAMPOS_CAMBIABLES, true)) {
            throw new ErrorApi('Ese dato no se puede cambiar por solicitud');
        }
    }
}
