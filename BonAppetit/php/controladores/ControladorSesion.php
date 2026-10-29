<?php
// Login / logout / quien es el usuario de la sesion. La clave la verifica el programa C++ (RepositorioUsuarios).
final class ControladorSesion
{
    public function __construct(private Nucleo $nucleo, private int $inactividad) {}

    public function iniciar(string $usuario, string $clave): array
    {
        if ($usuario === '' || $clave === '') {
            throw new ErrorApi('Debe rellenar todos los campos');
        }
        $r = $this->nucleo->ejecutar('login', ['usuario' => Validador::normalizarRut($usuario), 'clave' => $clave]);
        if (!$r['ok']) {
            // Mensaje unico: no revela si el RUT existe.
            throw new ErrorApi($r['codigo'] === 401 ? 'RUT o contraseña incorrectos' : $r['error'], $r['codigo']);
        }
        session_regenerate_id(true);  // evita fijacion de sesion
        $_SESSION['uid'] = $r['usuario']['id'];
        $_SESSION['rol'] = $r['usuario']['rol'];
        $_SESSION['ultimo'] = time();
        return $r['usuario'];
    }

    /** Devuelve el id del usuario con sesion valida o lanza 401. Renueva el reloj de inactividad. */
    public function exigir(?string $rol = null): int
    {
        if (empty($_SESSION['uid'])) {
            throw new ErrorApi('Debe iniciar sesión', 401);
        }
        if (time() - ($_SESSION['ultimo'] ?? 0) > $this->inactividad) {
            $this->cerrar();
            throw new ErrorApi('Su sesión se cerró por inactividad', 401);
        }
        if ($rol !== null && $_SESSION['rol'] !== $rol) {
            throw new ErrorApi('No tiene permiso para acceder a esta sección', 403);
        }
        $_SESSION['ultimo'] = time();
        return (int) $_SESSION['uid'];
    }

    public function cerrar(): void
    {
        $_SESSION = [];
        session_destroy();
    }
}
