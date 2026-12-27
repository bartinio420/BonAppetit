<?php
// Atiende una peticion: lee el JSON, crea los objetos, elige el controlador de la accion y responde JSON.
final class Aplicacion
{
    public function __construct(private array $config) {}

    public function atender(): never
    {
        ini_set('display_errors', '0');  // un aviso de PHP en medio de la respuesta romperia el JSON y mostraria rutas; queda en el log
        header('Content-Type: application/json; charset=utf-8');
        header('X-Content-Type-Options: nosniff');
        header('Cache-Control: no-store');
        $sesion = new Sesion($this->config['inactividad_s']);
        try {
            $datos = $this->leerDatos();
            $this->responder(200, ['ok' => true] + $this->despachar($sesion, $datos));
        } catch (ErrorApi $e) {
            $this->responder($e->http, ['ok' => false, 'error' => $e->getMessage()]);
        } catch (Throwable $e) {
            error_log('[bonappetit] ' . $e);  // el detalle queda en el log; al usuario no se le muestra
            $this->responder(500, ['ok' => false, 'error' => 'Ocurrió un error. Intente nuevamente']);
        }
    }

    private function leerDatos(): array
    {
        if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
            return [];
        }
        // Exigir JSON impide que otro sitio mande un formulario normal en nombre del usuario (CSRF).
        if (!str_starts_with($_SERVER['CONTENT_TYPE'] ?? '', 'application/json')) {
            throw new ErrorApi('Contenido no válido', 415);
        }
        $datos = json_decode((string) file_get_contents('php://input'), true);
        return is_array($datos) ? $datos : throw new ErrorApi('Datos no válidos');
    }

    private function despachar(Sesion $sesion, array $datos): array
    {
        // Todo es PHP salvo el recomendador, que es el unico que usa el programa C++.
        $bd = Bd::conexion($this->config['bd']);
        $nucleo = new Nucleo($this->config['nucleo'], $this->config['bd']);
        $repoUsuarios = new RepositorioUsuarios($bd);
        $repoPerfiles = new RepositorioPerfiles($bd);
        $repoAlergenos = new RepositorioAlergenos($bd);
        $repoPlatos = new RepositorioPlatos($bd);
        $repoPedidos = new RepositorioPedidos($bd);
        $repoValoraciones = new RepositorioValoraciones($bd);
        $repoFuncionarios = new RepositorioFuncionarios($bd);
        $repoSolicitudes = new RepositorioSolicitudes($bd);
        $repoAuditoria = new RepositorioAuditoria($bd);
        $repoReportes = new RepositorioReportes($bd);
        $repoPagos = new RepositorioPagos($bd);
        $autorizacion = new Autorizacion($repoUsuarios);

        $acceso = new ControladorSesion($sesion, $repoUsuarios, $autorizacion);
        $perfil = new ControladorPerfil($repoUsuarios, $repoPerfiles, $repoAlergenos, $autorizacion);
        $carta = new ControladorCarta($repoPlatos);
        $pedidos = new ControladorPedidos($repoPedidos, $repoPlatos, $repoUsuarios, $autorizacion);
        $caja = new ControladorCaja($repoPedidos, $repoPagos, $repoAuditoria, $autorizacion);
        $valoraciones = new ControladorValoraciones($repoValoraciones);
        $recomendador = new ControladorRecomendador($nucleo, $autorizacion);
        $cocina = new ControladorCocina($repoPlatos, $repoAlergenos, $repoAuditoria, $autorizacion);
        $menu = new ControladorMenu($repoPlatos, $repoAuditoria, $autorizacion);
        $personal = new ControladorPersonal($repoFuncionarios, $repoAuditoria, $autorizacion);
        $solicitudes = new ControladorSolicitudes($repoSolicitudes, $repoFuncionarios, $repoAuditoria, $autorizacion);
        $auditoria = new ControladorAuditoria($repoAuditoria, $autorizacion);
        $exportar = new ControladorExportar($repoReportes, $autorizacion);

        return match ($_SERVER['REQUEST_METHOD'] . ' ' . ($_GET['accion'] ?? '')) {
            'GET alergenos'  => ['alergenos' => $perfil->alergenos()],
            'POST registro'  => $perfil->registrar($datos) ?? ['mensaje' => 'Cuenta creada. Ya puede iniciar sesión'],
            'POST login'     => ['usuario' => $acceso->iniciar((string) ($datos['usuario'] ?? ''), (string) ($datos['clave'] ?? ''))],
            'POST logout'    => $acceso->cerrar() ?? ['mensaje' => 'Sesión cerrada'],
            'GET sesion'     => ['sesion' => $acceso->quien($sesion->exigir())],
            'GET perfil'     => ['perfil' => $perfil->obtener($sesion->exigir())],
            'POST perfil'    => $perfil->actualizar($sesion->exigir(), $datos) ?? ['mensaje' => 'Sus datos han sido actualizados'],
            'GET carta'      => $sesion->exigir() ? ['carta' => $carta->carta((string) ($_GET['local'] ?? ''))] : [],
            'GET pedidos'         => ['pedidos' => $pedidos->listar($sesion->exigir())],
            'GET platos-pedido'   => ['platos' => $pedidos->platos($sesion->exigir())],
            'POST pedido'         => $pedidos->crear($sesion->exigir(), $datos) ?? ['mensaje' => 'Pedido creado'],
            'POST pedido-avanzar' => $pedidos->avanzar($sesion->exigir(), $datos) ?? ['mensaje' => 'Pedido actualizado'],
            'GET caja'            => $caja->ver($sesion->exigir('Personal')),
            'POST cobrar'         => ['mensaje' => $caja->cobrar($sesion->exigir('Personal'), $datos)],
            'GET menu'        => ['menu' => $valoraciones->menuConMisNotas($sesion->exigir())],
            'POST valorar'    => $valoraciones->valorar($sesion->exigir(), $datos) ?? ['mensaje' => 'Gracias por tu opinión'],
            'POST recomendar' => ['recomendaciones' => $recomendador->recomendar($sesion->exigir(), $datos)],
            'POST entrenar'   => ['entrenamiento' => $recomendador->entrenar($sesion->exigir('Personal'))],
            'GET platos'        => $menu->listar($sesion->exigir('Personal')),
            'POST plato'        => ['mensaje' => $menu->guardar($sesion->exigir('Personal'), $datos)],
            'POST plato-estado' => $menu->cambiarEstado($sesion->exigir('Personal'), $datos) ?? ['mensaje' => 'Menú actualizado'],
            'GET cocina'          => $cocina->listar($sesion->exigir('Personal')),
            'POST cocina-validar' => $cocina->validar($sesion->exigir('Personal'), $datos) ?? ['mensaje' => 'Alérgenos validados'],
            'GET yo'               => $personal->yo($sesion->exigir('Personal')),
            'GET personal'         => $personal->listar($sesion->exigir('Personal')),
            'POST personal'        => $personal->registrar($sesion->exigir('Personal'), $datos) ?? ['mensaje' => 'El funcionario ha sido registrado correctamente'],
            'POST personal-estado' => $personal->cambiarEstado($sesion->exigir('Personal'), $datos) ?? ['mensaje' => 'Estado actualizado'],
            'GET solicitudes'         => $solicitudes->listar($sesion->exigir('Personal')),
            'POST solicitud'          => $solicitudes->solicitar($sesion->exigir('Personal'), $datos) ?? ['mensaje' => 'Solicitud enviada. Los datos cambian cuando sea aprobada'],
            'POST solicitud-resolver' => $solicitudes->resolver($sesion->exigir('Personal'), $datos) ?? ['mensaje' => 'Solicitud resuelta'],
            'GET auditoria' => $auditoria->listar($sesion->exigir('Personal')),
            'GET exportar'  => $exportar->datos($sesion->exigir(), (string) ($_GET['tipo'] ?? '')),
            default => throw new ErrorApi('Acción no encontrada', 404),
        };
    }

    private function responder(int $http, array $cuerpo): never
    {
        http_response_code($http);
        echo json_encode($cuerpo, JSON_UNESCAPED_UNICODE);
        exit;
    }
}
