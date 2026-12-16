<?php
// Registro de clientes y su perfil (alergias + preferencias de comida).
final class ControladorPerfil
{
    public function __construct(
        private RepositorioUsuarios $usuarios,
        private RepositorioPerfiles $perfiles,
        private RepositorioAlergenos $alergenos,
        private Autorizacion $autorizacion,
    ) {}

    /** @return Alergeno[] */
    public function alergenos(): array
    {
        return $this->alergenos->listar();
    }

    public function registrar(array $d): void
    {
        $rut = Validador::normalizarRut((string) ($d['rut'] ?? ''));
        $nombre = trim((string) ($d['nombre'] ?? ''));
        $correo = strtolower(trim((string) ($d['correo'] ?? '')));
        $clave = (string) ($d['clave'] ?? '');

        if ($nombre === '' || $rut === '' || $correo === '' || $clave === '') {
            throw new ErrorApi('Debe rellenar todos los campos obligatorios');
        }
        if (!Validador::rut($rut) || !Validador::correo($correo) || !Validador::nombre($nombre)) {
            throw new ErrorApi('El formato de algún dato no es válido');
        }
        if (!Validador::clave($clave)) {
            throw new ErrorApi('La contraseña debe tener al menos 8 caracteres, con letras y números');
        }
        if (empty($d['consentimiento'])) {
            throw new ErrorApi('Debe aceptar el uso de sus datos para guardar sus alergias');
        }
        $preferencias = $this->preferencias($d);
        if ($this->usuarios->enUso($rut, $correo)) {
            throw new ErrorApi('El RUT o el correo ya se encuentran registrados', 409);
        }
        $cliente = new Cliente(0, $rut, $nombre, $correo);
        $credencial = Credencial::nueva($clave);
        $this->usuarios->transaccion(function () use ($cliente, $credencial, $preferencias) {
            $id = $this->usuarios->crearCliente($cliente, $credencial);
            $this->perfiles->guardar($id, $preferencias);
        });
    }

    public function obtener(int $uid): array
    {
        $u = $this->autorizacion->activo($uid);
        $p = $this->perfiles->cargar($uid);
        return ['rut' => $u->usuario, 'nombre' => $u->nombre, 'correo' => $u->correo, 'rol' => $u->rol(), 'alergias' => $p->alergias,
                'preferencias' => ['vegetariano' => (int) $p->vegetariano, 'sin_gluten' => (int) $p->sinGluten]];
    }

    public function actualizar(int $uid, array $d): void
    {
        $this->perfiles->guardar($uid, $this->preferencias($d));
    }

    private function preferencias(array $d): Preferencias
    {
        $p = Preferencias::declarar($d);
        return $this->alergenos->existen($p->alergias) ? $p : throw new ErrorApi('Alérgeno no válido');
    }
}
