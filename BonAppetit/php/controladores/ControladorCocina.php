<?php
// Validacion de alergenos por Cocina. Solo el cargo Cocina puede hacerlo.
final class ControladorCocina
{
    public function __construct(
        private RepositorioPlatos $platos,
        private RepositorioAlergenos $alergenos,
        private RepositorioAuditoria $auditoria,
        private Autorizacion $autorizacion,
    ) {}

    public function listar(int $uid): array
    {
        $this->autorizacion->cocina($uid);
        return ['platos' => $this->platos->listar()];
    }

    public function validar(int $uid, array $d): void
    {
        $actor = $this->autorizacion->cocina($uid);
        $platoId = (int) ($d['platoId'] ?? 0);
        if ($platoId < 1 || !is_array($d['alergenos'] ?? [])) {
            throw new ErrorApi('El formato del dato no es válido');
        }
        $ids = array_values(array_unique(array_map('intval', $d['alergenos'] ?? [])));
        if (!$this->alergenos->existen($ids)) {
            throw new ErrorApi('Alérgeno no válido');
        }
        $plato = $this->platos->buscar($platoId) ?? throw new ErrorApi('El plato no existe', 404);
        $plato->validar($ids, $actor);
        $this->platos->transaccion(function () use ($plato, $actor) {
            $this->platos->guardarValidacion($plato);
            $this->auditoria->registrar($actor, "Validó los alérgenos de «{$plato->nombre}» (" . count($plato->alergenos()) . ' alérgenos)');
        });
    }
}
