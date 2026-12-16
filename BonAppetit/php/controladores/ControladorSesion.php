<?php
// Login / logout / quien es el usuario de la sesion.
final class ControladorSesion
{
    public function __construct(
        private Sesion $sesion,
        private RepositorioUsuarios $usuarios,
        private Autorizacion $autorizacion,
    ) {}

    public function iniciar(string $usuario, string $clave): array
    {
        if ($usuario === '' || $clave === '') {
            throw new ErrorApi('Debe rellenar todos los campos');
        }
        // Mensaje unico: no revela si el RUT existe.
        $u = $this->usuarios->porCredenciales(Validador::normalizarRut($usuario), $clave)
            ?? throw new ErrorApi('RUT o contraseña incorrectos', 401);
        $this->sesion->abrir($u);
        return ['id' => $u->id, 'nombre' => $u->nombre, 'rol' => $u->rol(), 'pagina' => $u->paginaInicio()];
    }

    public function quien(int $uid): array
    {
        return $this->autorizacion->activo($uid)->resumen();
    }

    public function cerrar(): void
    {
        $this->sesion->cerrar();
    }
}
