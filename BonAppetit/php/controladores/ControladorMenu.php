<?php
// Menu de platos: crear, editar, dar de baja y volver a ofrecer. Solo el Administrador.
// Aqui no se tocan los alergenos: los valida Cocina (ControladorCocina).
final class ControladorMenu
{
    private const PRECIO_MAXIMO = 1000000;

    public function __construct(
        private RepositorioPlatos $platos,
        private RepositorioAuditoria $auditoria,
        private Autorizacion $autorizacion,
    ) {}

    public function listar(int $uid): array
    {
        $this->autorizacion->menu($uid);
        $locales = $this->platos->localesPorPlato();
        return ['categorias' => Plato::CATEGORIAS, 'locales' => $this->platos->locales(),
                'platos' => array_map(fn(Plato $p) => $p->jsonSerialize() + ['locales' => $locales[$p->id] ?? []], $this->platos->listar())];
    }

    /** Crea el plato (sin platoId) o lo edita. Devuelve el mensaje para la pantalla. */
    public function guardar(int $uid, array $d): string
    {
        $actor = $this->autorizacion->menu($uid);
        $nombre = trim((string) ($d['nombre'] ?? ''));
        $descripcion = trim((string) ($d['descripcion'] ?? ''));
        $categoria = (string) ($d['categoria'] ?? '');
        $precio = filter_var($d['precio'] ?? null, FILTER_VALIDATE_INT, ['options' => ['min_range' => 1, 'max_range' => self::PRECIO_MAXIMO]]);
        if (!Validador::nombre($nombre, 60) || mb_strlen($descripcion) > 120 || $precio === false
            || !in_array($categoria, Plato::CATEGORIAS, true) || !is_array($d['locales'] ?? null)) {
            throw new ErrorApi('El formato del dato no es válido');
        }
        $locales = array_values(array_unique(array_map('intval', $d['locales'])));
        if (!$locales || array_diff($locales, array_column($this->platos->locales(), 'id'))) {
            throw new ErrorApi('Elija al menos un local donde se ofrecerá el plato');
        }

        $id = (int) ($d['platoId'] ?? 0);
        $antes = $id ? ($this->platos->buscar($id) ?? throw new ErrorApi('El plato no existe', 404)) : null;
        $datos = [$nombre, $descripcion, $categoria, $precio, !empty($d['vegetariano']), !empty($d['sinGluten'])];
        $plato = $antes ? $antes->editar(...$datos) : Plato::nuevo(...$datos);
        if ($this->platos->repetido($plato)) {
            throw new ErrorApi('Ya existe un plato con ese nombre en esta categoría', 409);
        }

        $this->platos->transaccion(function () use ($plato, $locales, $antes, $actor) {
            $this->platos->guardar($plato, $locales);
            $cambioPrecio = $antes && $antes->precio !== $plato->precio ? " (precio: {$antes->precio} → {$plato->precio})" : '';
            $this->auditoria->registrar($actor, ($antes ? 'Editó' : 'Creó') . " el plato «{$plato->nombre}»$cambioPrecio");
        });
        return ($antes ? 'El plato ha sido actualizado' : 'El plato ha sido creado')
            . ($plato->validadoPor() ? '' : '. Cocina debe validar sus alérgenos para que se recomiende');
    }

    /** Baja: el plato deja de ofrecerse, pero no se borra, asi los pedidos y calificaciones lo conservan. */
    public function cambiarEstado(int $uid, array $d): void
    {
        $actor = $this->autorizacion->menu($uid);
        if (!is_bool($d['disponible'] ?? null)) {
            throw new ErrorApi('El formato del dato no es válido');
        }
        $plato = $this->platos->buscar((int) ($d['platoId'] ?? 0)) ?? throw new ErrorApi('El plato no existe', 404);
        if ($plato->disponible === $d['disponible']) {
            return;  // ya estaba asi: no hay nada que cambiar ni auditar
        }
        $this->platos->transaccion(function () use ($plato, $d, $actor) {
            $this->platos->guardarDisponible($plato->id, $d['disponible']);
            $this->auditoria->registrar($actor, ($d['disponible'] ? 'Volvió a ofrecer' : 'Dio de baja') . " el plato «{$plato->nombre}»");
        });
    }
}
