<?php
// Unica puerta de entrada de los formularios:  api.php?accion=login  (JSON de entrada y de salida).
declare(strict_types=1);

$base = dirname(__DIR__) . '/php/';
require $base . 'autocarga.php';
(new Aplicacion(require $base . 'config.php'))->atender();
