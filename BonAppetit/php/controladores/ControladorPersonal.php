<?php
// Administracion de funcionarios: valida el formato, revisa permisos (Autorizacion) y guarda (repositorios).
// Las solicitudes de cambio y la auditoria tienen sus propios controladores.
final class ControladorPersonal
{
    public function __construct(
        private RepositorioFuncionarios $funcionarios,
        private RepositorioAuditoria $auditoria,
        private Autorizacion $autorizacion,
    ) {}

    public function yo(int $uid): array
    {
        $u = $this->autorizacion->personal($uid);
        return ['usuario' => $u->resumen(),
                'ficha' => $this->funcionarios->buscarPorUsuario($u->id),  // solo la propia: el id sale de la sesion
                'cargos' => array_map(fn(Cargo $c) => ['nombre' => $c->nombre(), 'descripcion' => $c->descripcion()], Cargo::todos()),
                'generos' => Validador::GENEROS];
    }

    public function listar(int $uid): array
    {
        $this->autorizacion->gestion($uid);
        return ['funcionarios' => $this->funcionarios->listar()];
    }

    public function registrar(int $uid, array $d): void
    {
        $f = [];
        foreach (['nombres', 'apellidos', 'rut', 'nacimiento', 'telefono', 'emergencia', 'genero', 'correo', 'cargo'] as $k) {
            $f[$k] = trim((string) ($d[$k] ?? ''));
        }
        $clave = (string) ($d['clave'] ?? '');
        if (in_array('', $f, true) || $clave === '') {
            throw new ErrorApi('Debe rellenar todos los campos obligatorios');
        }
        $f['rut'] = Validador::normalizarRut($f['rut']);
        $f['correo'] = strtolower($f['correo']);
        if (!Validador::nombre($f['nombres'], 60) || !Validador::nombre($f['apellidos'], 60)
            || !Validador::rut($f['rut']) || !Validador::correo($f['correo']) || !Validador::telefono($f['telefono'])
            || !Validador::fechaNacimiento($f['nacimiento']) || !in_array($f['genero'], Validador::GENEROS, true)
            || mb_strlen($f['emergencia']) > 120) {
            throw new ErrorApi('El formato del dato no es válido');
        }
        if (!Validador::clave($clave)) {
            throw new ErrorApi('La contraseña debe tener al menos 8 caracteres, con letras y números');
        }

        $actor = $this->autorizacion->gestion($uid);
        try {
            $cargo = Cargo::crear($f['cargo']);
        } catch (InvalidArgumentException $e) {
            throw new ErrorApi($e->getMessage());
        }
        if ($this->funcionarios->rutOCorreoEnUso($f['rut'], $f['correo'])) {
            throw new ErrorApi('El RUT o el correo ya se encuentran registrados', 409);
        }
        $funcionario = new Funcionario(0, 0, $f['nombres'], $f['apellidos'], $f['rut'], $f['nacimiento'], $f['telefono'],
            $f['emergencia'], $f['genero'], $f['correo'], $cargo);
        $credencial = Credencial::nueva($clave);
        $this->funcionarios->transaccion(function () use ($funcionario, $credencial, $actor) {
            $this->funcionarios->crear($funcionario, $credencial);
            $this->auditoria->registrar($actor, "Registró al funcionario {$funcionario->nombreCompleto()} ({$funcionario->cargo->nombre()})");
        });
    }

    public function cambiarEstado(int $uid, array $d): void
    {
        $id = (int) ($d['funcionarioId'] ?? 0);
        if ($id < 1 || !isset($d['activo'])) {
            throw new ErrorApi('El formato del dato no es válido');
        }
        $actor = $this->autorizacion->gestion($uid);
        $f = $this->funcionarios->buscar($id) ?? throw new ErrorApi('El funcionario no existe', 404);

        $antes = $f->estaActivo();
        if ($d['activo']) {
            $f->activar();
        } else {
            $f->desactivar($actor, $this->funcionarios->contarAdministradoresActivos());
        }
        if ($f->estaActivo() === $antes) {
            return;  // ya estaba asi: no hay nada que cambiar ni auditar
        }
        $this->funcionarios->transaccion(function () use ($f, $actor) {
            $this->funcionarios->guardarActivo($f);
            $this->auditoria->registrar($actor, ($f->estaActivo() ? 'Reactivó' : 'Desactivó') . " la cuenta de {$f->nombreCompleto()}");
        });
    }
}
