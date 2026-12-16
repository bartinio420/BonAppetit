<?php
final class RepositorioAlergenos extends Repositorio
{
    /** @return Alergeno[] */
    public function listar(): array
    {
        return array_map(fn($f) => new Alergeno($f['id'], $f['nombre']),
            $this->bd->query('SELECT id, nombre FROM alergenos ORDER BY nombre')->fetchAll());
    }

    /** True si todos los ids son alergenos registrados. @param int[] $ids sin repetir */
    public function existen(array $ids): bool
    {
        if (!$ids) {
            return true;
        }
        $marcas = implode(',', array_fill(0, count($ids), '?'));
        $q = $this->bd->prepare("SELECT COUNT(*) FROM alergenos WHERE id IN ($marcas)");
        $q->execute($ids);
        return (int) $q->fetchColumn() === count($ids);
    }
}
