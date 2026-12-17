<?php
// Plato del menu. Mientras Cocina no valide sus alergenos, el recomendador no lo muestra.
final class Plato implements JsonSerializable
{
    public const CATEGORIAS = ['Entrada', 'Fondo', 'Postre', 'Bebida'];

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

    /** Plato que todavia no se guarda: se ofrece desde ya, pero no se recomienda hasta que Cocina lo valide. */
    public static function nuevo(string $nombre, string $descripcion, string $categoria, int $precio, bool $vegetariano, bool $sinGluten): self
    {
        return new self(0, $nombre, $descripcion, $categoria, $precio, $vegetariano, $sinGluten, 0, true, [], null, '', '');
    }

    /** El plato con sus datos nuevos. Si cambia algo que puede alterar sus alergenos, pierde la validacion: Cocina debe revisarlo otra vez. */
    public function editar(string $nombre, string $descripcion, string $categoria, int $precio, bool $vegetariano, bool $sinGluten): self
    {
        $mismaReceta = [$nombre, $descripcion, $vegetariano, $sinGluten]
            === [$this->nombre, $this->descripcion, $this->vegetariano, $this->sinGluten];
        return new self($this->id, $nombre, $descripcion, $categoria, $precio, $vegetariano, $sinGluten, $this->picante, $this->disponible,
            $this->alergenos, ...($mismaReceta ? [$this->validadoPor, $this->validador, $this->validadoEn] : [null, '', '']));
    }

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

    /** Ficha completa: solo para Cocina y el Administrador (lleva el nombre de quien lo valido). */
    public function jsonSerialize(): array
    {
        return $this->resumen() + ['descripcion' => $this->descripcion, 'vegetariano' => $this->vegetariano,
            'sinGluten' => $this->sinGluten, 'picante' => $this->picante, 'disponible' => $this->disponible,
            'alergenos' => $this->alergenos, 'validado' => (bool) $this->validadoPor,
            'validadoPor' => $this->validador, 'validadoEn' => $this->validadoEn];
    }
}
