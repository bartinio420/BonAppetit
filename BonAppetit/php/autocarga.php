<?php
// Carga cada clase desde su archivo la primera vez que se usa: hay una clase por archivo.
spl_autoload_register(static function (string $clase): void {
    foreach (['', 'modelo/', 'repositorios/', 'controladores/'] as $carpeta) {
        $archivo = __DIR__ . "/$carpeta$clase.php";
        if (is_file($archivo)) {
            require_once $archivo;
            return;
        }
    }
    require_once __DIR__ . '/modelo/Cargo.php';  // la excepcion: Administrador, Garzon, Cocina... van juntos con Cargo
});
