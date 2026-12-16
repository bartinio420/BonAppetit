<?php
// Plato del menu. Mientras Cocina no valide sus alergenos, el recomendador no lo muestra.
final class Plato implements JsonSerializable
{
    /** @param int[] $alergenos ids de los alergenos que contiene */
    public function __construct(
        public readonly int $id,
        public readonly string $nombre,
        public readonly string $descripcion,
        public readonly string $categoria,
        public readonly int $precio,  // en pesos chilenos
        public readonly bool $vegetariano,
        public readonly bool $sinGluten,
        public readonly int $picante,
        public readonly bool $disponible,
        private array $alergenos,
        private ?int $validadoPor,    // id de quien lo valido en Cocina; null = sin validar
        private string $validador,    // su nombre
        private string $validadoEn,
    ) {}

    /** Cocina reviso el plato: estos son sus alergenos. La fecha la pone MySQL al guardar. */
    public function validar(array $alergenos, Usuario $cocina): void
    {
        $this->alergenos = $alergenos;
        $this->validadoPor = $cocina->id;
        $this->validador = $cocina->nombre;
    }

    /** @return int[] */
    public function alergenos(): array { return $this->alergenos; }
    public function validadoPor(): ?int { return $this->validadoPor; }

    /** Lo minimo para pedirlo o calificarlo. */
    public function resumen(): array
    {
        return ['id' => $this->id, 'nombre' => $this->nombre, 'categoria' => $this->categoria, 'precio' => $this->precio];
    }

    /** Lo que ve el cliente en la carta. */
    public function enCarta(): array
    {
        return $this->resumen() + ['descripcion' => $this->descripcion,
            'vegetariano' => (int) $this->vegetariano, 'sin_gluten' => (int) $this->sinGluten,
            'alergenos' => $this->alergenos, 'validado' => (bool) $this->validadoPor];
    }

    /** Ficha completa: solo para Cocina (lleva el nombre de quien lo valido). */
    public function jsonSerialize(): array
    {
        return $this->resumen() + ['descripcion' => $this->descripcion, 'vegetariano' => $this->vegetariano,
            'sinGluten' => $this->sinGluten, 'picante' => $this->picante, 'disponible' => $this->disponible,
            'alergenos' => $this->alergenos, 'validado' => (bool) $this->validadoPor,
            'validadoPor' => $this->validador, 'validadoEn' => $this->validadoEn];
    }
}
