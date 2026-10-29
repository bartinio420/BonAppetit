<?php
// Pide las recomendaciones y el entrenamiento al programa C++ (ControladorRecomendador de src/).
final class ControladorRecomendador
{
    public function __construct(private Nucleo $nucleo) {}

    public function recomendar(int $uid, array $d): array
    {
        $categoria = (string) ($d['categoria'] ?? '');
        $presupuesto = (int) ($d['presupuesto'] ?? 0);
        if (!in_array($categoria, ['', 'Entrada', 'Fondo', 'Postre', 'Bebida'], true) || $presupuesto < 0) {
            throw new ErrorApi('El formato de algún dato no es válido');
        }
        // El id sale de la sesion, nunca del navegador: nadie puede pedir las recomendaciones (ni alergias) de otro.
        $r = $this->nucleo->ejecutar('recomendar', ['usuarioId' => $uid, 'categoria' => $categoria, 'presupuesto' => $presupuesto]);
        if (!$r['ok']) {
            throw new ErrorApi($r['error'], $r['codigo']);
        }
        return $r['recomendaciones'];
    }

    public function entrenar(): array
    {
        $r = $this->nucleo->ejecutar('entrenar');
        if (!$r['ok']) {
            throw new ErrorApi($r['error'], $r['codigo']);
        }
        return $r;
    }
}
