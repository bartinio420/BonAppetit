<?php
// Puente hacia el programa C++ (solo el recomendador): le manda un comando con JSON por stdin y lee el JSON de respuesta por stdout.
final class Nucleo
{
    public function __construct(private string $exe, private array $bd) {}

    public function ejecutar(string $comando, array $datos = []): array
    {
        $env = array_merge(getenv(), [
            'BONAPPETIT_BD_HOST'    => $this->bd['host'],
            'BONAPPETIT_BD_PUERTO'  => $this->bd['puerto'],
            'BONAPPETIT_BD_USUARIO' => $this->bd['usuario'],
            'BONAPPETIT_BD_CLAVE'   => $this->bd['clave'],
            'BONAPPETIT_BD_NOMBRE'  => $this->bd['nombre'],
        ]);
        // Se pasa un arreglo (no un string): no hay shell, asi los datos del usuario no se interpretan como comandos.
        $proceso = proc_open([$this->exe, $comando], [0 => ['pipe', 'r'], 1 => ['pipe', 'w'], 2 => ['pipe', 'w']],
            $pipes, dirname($this->exe), $env);
        if (!is_resource($proceso)) {
            throw new RuntimeException('No se pudo ejecutar el programa C++');
        }
        fwrite($pipes[0], json_encode($datos ?: new stdClass, JSON_UNESCAPED_UNICODE));  // [] vacio seria un arreglo, el C++ espera objeto
        fclose($pipes[0]);
        $salida = stream_get_contents($pipes[1]);
        fclose($pipes[1]);
        fclose($pipes[2]);
        proc_close($proceso);  // el resultado va dentro del JSON ("ok")

        $respuesta = json_decode($salida, true);
        if (!is_array($respuesta)) {
            throw new RuntimeException('Respuesta invalida del programa C++');
        }
        if (!$respuesta['ok']) {
            // Un 500 es una falla interna del C++ (p. ej. SQL): va al log y el usuario ve el mensaje generico.
            throw $respuesta['codigo'] < 500 ? new ErrorApi($respuesta['error'], $respuesta['codigo']) : new RuntimeException($respuesta['error']);
        }
        return $respuesta;
    }
}
