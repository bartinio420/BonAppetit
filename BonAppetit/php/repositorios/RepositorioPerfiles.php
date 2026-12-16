<?php
// Perfil de comida de cada cliente: alergias y preferencias. El recomendador (C++) lee estas mismas tablas.
final class RepositorioPerfiles extends Repositorio
{
    /** Sin perfil guardado devuelve preferencias vacias. */
    public function cargar(int $usuarioId): Preferencias
    {
        $a = $this->bd->prepare('SELECT alergeno_id FROM usuario_alergias WHERE usuario_id = ?');
        $a->execute([$usuarioId]);
        $p = $this->bd->prepare('SELECT vegetariano, sin_gluten FROM usuario_preferencias WHERE usuario_id = ?');
        $p->execute([$usuarioId]);
        $fila = $p->fetch();
        return new Preferencias($a->fetchAll(PDO::FETCH_COLUMN), (bool) ($fila['vegetariano'] ?? 0), (bool) ($fila['sin_gluten'] ?? 0));
    }

    /** Reemplaza el perfil completo: todo o nada. */
    public function guardar(int $usuarioId, Preferencias $p): void
    {
        $this->transaccion(function () use ($usuarioId, $p) {
            $this->bd->prepare('INSERT INTO usuario_preferencias (usuario_id, vegetariano, sin_gluten) VALUES (?, ?, ?)
                                ON DUPLICATE KEY UPDATE vegetariano = VALUES(vegetariano), sin_gluten = VALUES(sin_gluten)')
                ->execute([$usuarioId, (int) $p->vegetariano, (int) $p->sinGluten]);
            $this->bd->prepare('DELETE FROM usuario_alergias WHERE usuario_id = ?')->execute([$usuarioId]);
            $ins = $this->bd->prepare('INSERT INTO usuario_alergias (usuario_id, alergeno_id) VALUES (?, ?)');
            foreach ($p->alergias as $alergenoId) {
                $ins->execute([$usuarioId, $alergenoId]);
            }
        });
    }
}
