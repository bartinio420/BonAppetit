<?php
// Solicitudes de cambio de datos sensibles (nombres, apellidos, genero, RUT): el funcionario las pide,
// Administrador o RR. HH. las aprueban o rechazan.
final class ControladorSolicitudes
{
    public function __construct(
        private RepositorioSolicitudes $solicitudes,
        private RepositorioFuncionarios $funcionarios,
        private RepositorioAuditoria $auditoria,
        private Autorizacion $autorizacion,
    ) {}

    /** El funcionario pide cambiar un dato de su propia ficha. El id sale de la sesion. */
    public function solicitar(int $uid, array $d): void
    {
        $campo = (string) ($d['campo'] ?? '');
        $nuevo = trim((string) ($d['nuevo'] ?? ''));
        $motivo = trim((string) ($d['motivo'] ?? ''));
        if (!in_array($campo, Funcionario::CAMPOS_CAMBIABLES, true) || $nuevo === '' || $motivo === '') {
            throw new ErrorApi('Debe rellenar todos los campos obligatorios');
        }
        $nuevo = $campo === 'rut' ? Validador::normalizarRut($nuevo) : $nuevo;
        $valido = match ($campo) {
            'rut'    => Validador::rut($nuevo),
            'genero' => in_array($nuevo, Validador::GENEROS, true),
            default  => Validador::nombre($nuevo, 60),
        };
        if (!$valido || mb_strlen($motivo) < 3 || mb_strlen($motivo) > 200) {
            throw new ErrorApi('El formato del dato no es válido');
        }

        $actor = $this->autorizacion->personal($uid);
        $funcionario = $this->funcionarios->buscarPorUsuario($actor->id) ?? throw new ErrorApi('No tiene una ficha de funcionario', 404);
        $solicitud = $funcionario->solicitarCambio($campo, $nuevo, $motivo);
        $this->solicitudes->transaccion(function () use ($solicitud, $actor) {
            $this->solicitudes->crear($solicitud);
            $this->auditoria->registrar($actor, "Solicitó el cambio de {$solicitud->campo}: {$solicitud->antes} → {$solicitud->nuevo}");
        });
    }

    public function listar(int $uid): array
    {
        $this->autorizacion->gestion($uid);
        return ['solicitudes' => $this->solicitudes->pendientes()];
    }

    public function resolver(int $uid, array $d): void
    {
        $id = (int) ($d['solicitudId'] ?? 0);
        if ($id < 1 || !isset($d['aprobar'])) {
            throw new ErrorApi('El formato del dato no es válido');
        }
        $aprobar = (bool) $d['aprobar'];
        $actor = $this->autorizacion->gestion($uid);
        $s = $this->solicitudes->buscar($id) ?? throw new ErrorApi('La solicitud no existe', 404);
        $funcionario = $s->funcionario;
        $detalle = "el cambio de {$s->campo} de {$funcionario->nombreCompleto()}: {$s->antes} → {$s->nuevo}";  // con el nombre de antes

        if ($aprobar) {
            $s->aprobar();
        } else {
            $s->rechazar();
        }
        $this->solicitudes->transaccion(function () use ($s, $funcionario, $aprobar, $actor, $detalle) {
            if ($aprobar) {
                if ($s->campo === 'rut' && $this->funcionarios->rutEnUso($s->nuevo, $funcionario->usuarioId)) {
                    throw new ErrorApi('El RUT ya se encuentra registrado', 409);
                }
                $this->funcionarios->guardarDatos($funcionario);
            }
            $this->solicitudes->guardarEstado($s);
            $this->auditoria->registrar($actor, ($aprobar ? 'Aprobó ' : 'Rechazó ') . $detalle);
        });
    }
}
