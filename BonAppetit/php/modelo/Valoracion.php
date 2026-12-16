<?php
// Opinion de un cliente sobre un plato que ya recibio. Nace sin nota y queda lista cuando el cliente la califica.
// Son los datos con los que se entrena la IA.
final class Valoracion implements JsonSerializable
{
    public function __construct(
        public readonly int $clienteId,
        public readonly Plato $plato,
        private ?int $calificacion = null,  // 1 a 5; null = aun no la califica
        private ?string $comentario = null,
    ) {}

    public function calificar(int $nota, string $comentario): void
    {
        if ($nota < 1 || $nota > 5) {
            throw new ErrorApi('La calificación debe ser de 1 a 5');
        }
        if (mb_strlen($comentario) > 500) {
            throw new ErrorApi('El comentario puede tener hasta 500 caracteres');
        }
        $this->calificacion = $nota;
        $this->comentario = $comentario;
    }

    public function calificacion(): ?int { return $this->calificacion; }
    public function comentario(): ?string { return $this->comentario; }

    public function jsonSerialize(): array
    {
        return $this->plato->resumen() + ['calificacion' => $this->calificacion, 'comentario' => $this->comentario];
    }
}
