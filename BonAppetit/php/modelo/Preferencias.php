<?php
// Lo que el cliente declaro en su perfil: sus alergias (o ninguna) y sus preferencias de comida.
final class Preferencias
{
    /** @param int[] $alergias ids de alergenos */
    public function __construct(
        public readonly array $alergias,
        public readonly bool $vegetariano,
        public readonly bool $sinGluten,
    ) {}

    /** Desde el formulario. Obliga a decidir: marcar alergias o marcar "No tengo alergias". */
    public static function declarar(array $d): self
    {
        $alergias = array_values(array_unique(array_map('intval', (array) ($d['alergias'] ?? []))));
        if (!$alergias && empty($d['sinAlergias'])) {
            throw new ErrorApi('Marque sus alergias o la opción "No tengo alergias"');
        }
        if ($alergias && !empty($d['sinAlergias'])) {
            throw new ErrorApi('No puede marcar alergias y "No tengo alergias" a la vez');
        }
        return new self($alergias, !empty($d['vegetariano']), !empty($d['sinGluten']));
    }
}
