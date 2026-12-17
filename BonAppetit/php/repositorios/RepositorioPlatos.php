<?php
// Platos del menu. Cada Plato sale siempre completo, con sus alergenos y quien los valido.
final class RepositorioPlatos extends Repositorio
{
    /** Con esto y armar() se lee un Plato; tambien lo usa RepositorioValoraciones. */
    public const COLUMNAS = "p.id, p.nombre, p.descripcion, p.categoria, p.precio, p.vegetariano, p.sin_gluten, p.picante, p.disponible,
        p.validado_por, COALESCE(u.nombre, '') AS validador, COALESCE(DATE_FORMAT(p.validado_en, '%d/%m/%Y %H:%i'), '') AS validado_en,
        (SELECT GROUP_CONCAT(a.alergeno_id ORDER BY a.alergeno_id) FROM plato_alergenos a WHERE a.plato_id = p.id) AS alergenos";
    public const TABLAS = 'platos p LEFT JOIN usuarios u ON u.id = p.validado_por';

    private const SELECT = 'SELECT ' . self::COLUMNAS . ' FROM ' . self::TABLAS . ' ';

    /** El menu completo. @return Plato[] */
    public function listar(): array
    {
        return $this->leer("ORDER BY CASE p.categoria WHEN 'Entrada' THEN 1 WHEN 'Fondo' THEN 2 WHEN 'Postre' THEN 3 ELSE 4 END, p.nombre");
    }

    /** @return Plato[] */
    public function disponibles(): array
    {
        return $this->leer('WHERE p.disponible = 1 ORDER BY p.categoria, p.nombre');
    }

    /** Carta de un tipo de local: cada uno tiene sus propios platos (tabla plato_locales). @return Plato[] */
    public function carta(string $tipoLocal): array
    {
        return $this->leer('JOIN plato_locales pl ON pl.plato_id = p.id JOIN locales l ON l.id = pl.local_id
                            WHERE l.tipo = ? AND p.disponible = 1 ORDER BY p.categoria, p.nombre', [$tipoLocal]);
    }

    public function buscar(int $id): ?Plato
    {
        return $this->leer('WHERE p.id = ?', [$id])[0] ?? null;
    }

    public function buscarDisponible(int $id): ?Plato
    {
        return $this->leer('WHERE p.id = ? AND p.disponible = 1', [$id])[0] ?? null;
    }

    /** Reemplaza los alergenos del plato y lo deja validado: todo o nada. */
    public function guardarValidacion(Plato $p): void
    {
        $this->transaccion(function () use ($p) {
            $this->bd->prepare('DELETE FROM plato_alergenos WHERE plato_id = ?')->execute([$p->id]);
            $ins = $this->bd->prepare('INSERT INTO plato_alergenos (plato_id, alergeno_id) VALUES (?, ?)');
            foreach ($p->alergenos() as $alergenoId) {
                $ins->execute([$p->id, $alergenoId]);
            }
            // Un plato con gluten no puede quedar marcado "sin gluten", aunque el Administrador lo haya puesto asi.
            $this->bd->prepare("UPDATE platos SET validado_por = ?, validado_en = NOW(), sin_gluten = sin_gluten AND NOT EXISTS
                                (SELECT 1 FROM plato_alergenos pa JOIN alergenos a ON a.id = pa.alergeno_id WHERE pa.plato_id = platos.id AND a.nombre = 'Gluten')
                                WHERE id = ?")->execute([$p->validadoPor(), $p->id]);
        });
    }

    /** Si otro plato de la misma categoria ya usa ese nombre. */
    public function repetido(Plato $p): bool
    {
        $q = $this->bd->prepare('SELECT 1 FROM platos WHERE nombre = ? AND categoria = ? AND id <> ?');
        $q->execute([$p->nombre, $p->categoria, $p->id]);
        return (bool) $q->fetch();
    }

    /** Crea el plato (id 0) o guarda sus cambios, y reemplaza los locales donde se ofrece: todo o nada. @param int[] $locales */
    public function guardar(Plato $p, array $locales): void
    {
        $this->transaccion(function () use ($p, $locales) {
            $datos = [$p->nombre, $p->descripcion, $p->categoria, $p->precio, (int) $p->vegetariano, (int) $p->sinGluten];
            if ($p->id) {
                // MySQL asigna de izquierda a derecha: validado_en ya ve el validado_por nuevo.
                $this->bd->prepare('UPDATE platos SET nombre = ?, descripcion = ?, categoria = ?, precio = ?, vegetariano = ?, sin_gluten = ?,
                                    validado_por = ?, validado_en = IF(validado_por IS NULL, NULL, validado_en) WHERE id = ?')
                    ->execute([...$datos, $p->validadoPor(), $p->id]);
                $this->bd->prepare('DELETE FROM plato_locales WHERE plato_id = ?')->execute([$p->id]);
            } else {
                $this->bd->prepare('INSERT INTO platos (nombre, descripcion, categoria, precio, vegetariano, sin_gluten) VALUES (?, ?, ?, ?, ?, ?)')
                    ->execute($datos);
            }
            $id = $p->id ?: (int) $this->bd->lastInsertId();
            $ins = $this->bd->prepare('INSERT INTO plato_locales (plato_id, local_id) VALUES (?, ?)');
            foreach ($locales as $localId) {
                $ins->execute([$id, $localId]);
            }
        });
    }

    public function guardarDisponible(int $id, bool $disponible): void
    {
        $this->bd->prepare('UPDATE platos SET disponible = ? WHERE id = ?')->execute([(int) $disponible, $id]);
    }

    /** Los locales del negocio: [['id' => 1, 'nombre' => ...], ...]. */
    public function locales(): array
    {
        return $this->bd->query('SELECT id, nombre FROM locales ORDER BY id')->fetchAll();
    }

    /** Locales donde se ofrece cada plato. @return array<int, int[]> */
    public function localesPorPlato(): array
    {
        return $this->bd->query('SELECT plato_id, local_id FROM plato_locales ORDER BY local_id')->fetchAll(PDO::FETCH_GROUP | PDO::FETCH_COLUMN);
    }

    public static function armar(array $f): Plato
    {
        return new Plato($f['id'], $f['nombre'], $f['descripcion'], $f['categoria'], $f['precio'], (bool) $f['vegetariano'],
            (bool) $f['sin_gluten'], $f['picante'], (bool) $f['disponible'],
            array_map('intval', $f['alergenos'] === null ? [] : explode(',', $f['alergenos'])),
            $f['validado_por'], $f['validador'], $f['validado_en']);
    }

    /** @return Plato[] */
    private function leer(string $resto, array $valores = []): array
    {
        $q = $this->bd->prepare(self::SELECT . $resto);
        $q->execute($valores);
        return array_map([self::class, 'armar'], $q->fetchAll());
    }
}
