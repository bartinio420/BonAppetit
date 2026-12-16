<?php
// Pide las recomendaciones y el entrenamiento al programa C++ (ControladorRecomendador de src/).
final class ControladorRecomendador
{
    public function __construct(private Nucleo $nucleo, private Autorizacion $autorizacion) {}

    public function recomendar(int $uid, array $d): array
    {
        $categoria = (string) ($d['categoria'] ?? '');
        if (!in_array($categoria, ['', 'Entrada', 'Fondo', 'Postre', 'Bebida'], true)) {
            throw new ErrorApi('El formato de algún dato no es válido');
        }
        // El id sale de la sesion, nunca del navegador: nadie puede pedir las recomendaciones (ni alergias) de otro.
        return $this->nucleo->ejecutar('recomendar', ['usuarioId' => $uid, 'categoria' => $categoria])['recomendaciones'];
    }

    public function entrenar(int $uid): array
    {
        $this->autorizacion->entrenador($uid);
        return $this->nucleo->ejecutar('entrenar');
    }
}
