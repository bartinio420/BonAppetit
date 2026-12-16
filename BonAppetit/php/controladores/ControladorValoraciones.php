<?php
// Calificacion (1 a 5) y comentario de los platos que el cliente ya recibio.
final class ControladorValoraciones
{
    public function __construct(private RepositorioValoraciones $valoraciones) {}

    public function valorar(int $uid, array $d): void
    {
        $v = $this->valoraciones->buscar($uid, (int) ($d['platoId'] ?? 0))
            ?? throw new ErrorApi('Solo puedes calificar platos de tus pedidos que ya están listos', 403);
        $v->calificar((int) ($d['calificacion'] ?? 0), trim((string) ($d['comentario'] ?? '')));
        $this->valoraciones->guardar($v);
    }

    /** @return Valoracion[] */
    public function menuConMisNotas(int $uid): array
    {
        return $this->valoraciones->listar($uid);
    }
}
