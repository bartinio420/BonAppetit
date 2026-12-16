<?php
// Carta de cada local.
final class ControladorCarta
{
    private const LOCALES = ['restaurante' => 'Restaurante', 'foodtruck' => 'Food truck'];

    public function __construct(private RepositorioPlatos $platos) {}

    public function carta(string $local): array
    {
        $tipo = self::LOCALES[$local] ?? throw new ErrorApi('Local no válido');
        return array_map(fn(Plato $p) => $p->enCarta(), $this->platos->carta($tipo));
    }
}
