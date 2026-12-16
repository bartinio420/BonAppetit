<?php
// Sesion del usuario en el servidor. Es la unica clase que toca $_SESSION.
final class Sesion
{
    public function __construct(private int $inactividad)
    {
        session_name('bonappetit');
        session_set_cookie_params(['httponly' => true, 'samesite' => 'Strict']);
        session_start();
    }

    public function abrir(Usuario $u): void
    {
        session_regenerate_id(true);  // evita fijacion de sesion
        $_SESSION['uid'] = $u->id;
        $_SESSION['rol'] = $u->rol();
        $_SESSION['ultimo'] = time();
    }

    /** Devuelve el id del usuario con sesion valida o lanza 401 (403 si no es de ese rol). Renueva el reloj de inactividad. */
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
