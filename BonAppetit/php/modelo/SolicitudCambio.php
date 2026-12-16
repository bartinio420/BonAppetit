<?php
// Cambio de un dato sensible que pide un funcionario. La ficha no cambia hasta que Administrador o RR. HH. la aprueba.
final class SolicitudCambio implements JsonSerializable
{
    public function __construct(
        public readonly int $id,  // 0 = todavia no guardada
        public readonly Funcionario $funcionario,
        public readonly string $campo,
        public readonly string $antes,
        public readonly string $nuevo,
        public readonly string $motivo,
        public readonly string $fecha = '',
        private string $estado = 'Pendiente',
    ) {}

    /** El dato nuevo pasa a la ficha del funcionario. */
    public function aprobar(): void
    {
        $this->resolver('Aprobada');
        $this->funcionario->cambiar($this->campo, $this->nuevo);
    }

    public function rechazar(): void
    {
        $this->resolver('Rechazada');
    }

    public function estado(): string
    {
        return $this->estado;
    }

    public function jsonSerialize(): array
    {
        return ['id' => $this->id, 'funcionario_id' => $this->funcionario->id, 'funcionario' => $this->funcionario->nombreCompleto(),
                'cargo' => $this->funcionario->cargo->nombre(), 'campo' => $this->campo, 'antes' => $this->antes,
                'nuevo' => $this->nuevo, 'motivo' => $this->motivo, 'fecha' => $this->fecha];
    }

    private function resolver(string $estado): void
    {
        if ($this->estado !== 'Pendiente') {
            throw new ErrorApi('La solicitud ya fue resuelta', 409);
        }
        $this->estado = $estado;
    }
}
