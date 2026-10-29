<?php
// Unica puerta de entrada de los formularios:  api.php?accion=login  (JSON de entrada y de salida).
declare(strict_types=1);

$base = dirname(__DIR__) . '/php/';
foreach (['ErrorApi', 'Bd', 'Nucleo', 'Validador', 'controladores/ControladorSesion', 'controladores/ControladorPerfil',
          'controladores/ControladorValoraciones', 'controladores/ControladorRecomendador'] as $archivo) {
    require_once $base . $archivo . '.php';
}
$config = require $base . 'config.php';

header('Content-Type: application/json; charset=utf-8');
header('X-Content-Type-Options: nosniff');
header('Cache-Control: no-store');

session_name('bonappetit');
session_set_cookie_params(['httponly' => true, 'samesite' => 'Strict']);
session_start();

function responder(int $http, array $cuerpo): never
{
    http_response_code($http);
    echo json_encode($cuerpo, JSON_UNESCAPED_UNICODE);
    exit;
}

try {
    $metodo = $_SERVER['REQUEST_METHOD'];
    $datos = [];
    if ($metodo === 'POST') {
        // Exigir JSON impide que otro sitio mande un formulario normal en nombre del usuario (CSRF).
        if (!str_starts_with($_SERVER['CONTENT_TYPE'] ?? '', 'application/json')) {
            throw new ErrorApi('Contenido no válido', 415);
        }
        $datos = json_decode((string) file_get_contents('php://input'), true);
        if (!is_array($datos)) {
            throw new ErrorApi('Datos no válidos');
        }
    }

    // Se instancian los controladores.
    $bd = Bd::conexion($config['bd']);
    $nucleo = new Nucleo($config['nucleo'], $config['bd']);
    $sesion = new ControladorSesion($nucleo, $config['inactividad_s']);
    $perfil = new ControladorPerfil($bd);
    $valoraciones = new ControladorValoraciones($bd);
    $recomendador = new ControladorRecomendador($nucleo);

    $accion = $metodo . ' ' . ($_GET['accion'] ?? '');
    $salida = match ($accion) {
        'GET alergenos'  => ['alergenos' => $perfil->alergenos()],
        'POST registro'  => $perfil->registrar($datos) ?? ['mensaje' => 'Cuenta creada. Ya puede iniciar sesión'],
        'POST login'     => ['usuario' => $sesion->iniciar((string) ($datos['usuario'] ?? ''), (string) ($datos['clave'] ?? ''))],
        'POST logout'    => $sesion->cerrar() ?? ['mensaje' => 'Sesión cerrada'],
        'GET perfil'     => ['perfil' => $perfil->obtener($sesion->exigir())],
        'POST perfil'    => $perfil->actualizar($sesion->exigir(), $datos) ?? ['mensaje' => 'Sus datos han sido actualizados'],
        'GET menu'       => ['menu' => $valoraciones->menuConMisNotas($sesion->exigir())],
        'POST valorar'   => $valoraciones->valorar($sesion->exigir(), $datos) ?? ['mensaje' => 'Gracias por tu opinión'],
        'POST recomendar' => ['recomendaciones' => $recomendador->recomendar($sesion->exigir(), $datos)],
        'POST entrenar'  => $sesion->exigir('Personal') ? ['entrenamiento' => $recomendador->entrenar()] : [],
        default          => throw new ErrorApi('Acción no encontrada', 404),
    };
    responder(200, ['ok' => true] + $salida);
} catch (ErrorApi $e) {
    responder($e->http, ['ok' => false, 'error' => $e->getMessage()]);
} catch (Throwable $e) {
    error_log('[bonappetit] ' . $e);  // el detalle queda en el log; al usuario no se le muestra
    responder(500, ['ok' => false, 'error' => 'Ocurrió un error. Intente nuevamente']);
}
