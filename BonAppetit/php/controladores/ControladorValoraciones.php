<?php
// Calificacion (1 a 5) y comentario de un plato. Son los datos con los que se entrena la IA.
final class ControladorValoraciones
{
    public function __construct(private PDO $bd) {}

    public function valorar(int $uid, array $d): void
    {
        $platoId = (int) ($d['platoId'] ?? 0);
        $nota = (int) ($d['calificacion'] ?? 0);
        $comentario = trim((string) ($d['comentario'] ?? ''));

        if ($nota < 1 || $nota > 5) {
            throw new ErrorApi('La calificación debe ser de 1 a 5');
        }
        if (mb_strlen($comentario) > 500) {
            throw new ErrorApi('El comentario puede tener hasta 500 caracteres');
        }
        $existe = $this->bd->prepare('SELECT 1 FROM platos WHERE id = ?');
        $existe->execute([$platoId]);
        if (!$existe->fetch()) {
            throw new ErrorApi('El plato no existe', 404);
        }
        // Una valoracion por cliente y plato: si vuelve a calificar, se actualiza.
        $this->bd->prepare('INSERT INTO valoraciones (usuario_id, plato_id, calificacion, comentario) VALUES (?, ?, ?, ?)
                            ON DUPLICATE KEY UPDATE calificacion = VALUES(calificacion), comentario = VALUES(comentario),
                                creado = CURRENT_TIMESTAMP')
            ->execute([$uid, $platoId, $nota, $comentario]);
    }

    /** Menu disponible con la nota que ese cliente ya le puso a cada plato (null si no lo ha calificado). */
    public function menuConMisNotas(int $uid): array
    {
        $q = $this->bd->prepare('SELECT p.id, p.nombre, p.categoria, p.precio, v.calificacion, v.comentario
                                 FROM platos p LEFT JOIN valoraciones v ON v.plato_id = p.id AND v.usuario_id = ?
                                 WHERE p.disponible = 1 ORDER BY p.categoria, p.nombre');
        $q->execute([$uid]);
        return $q->fetchAll();
    }
}
