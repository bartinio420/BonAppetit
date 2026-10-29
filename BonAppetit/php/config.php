<?php
// Configuracion. Se puede cambiar con las mismas variables de entorno que usa el programa C++.
return [
    'bd' => [
        'host'    => getenv('BONAPPETIT_BD_HOST') ?: '127.0.0.1',
        'puerto'  => getenv('BONAPPETIT_BD_PUERTO') ?: '3306',
        'usuario' => getenv('BONAPPETIT_BD_USUARIO') ?: 'root',
        'clave'   => getenv('BONAPPETIT_BD_CLAVE') ?: '',
        'nombre'  => getenv('BONAPPETIT_BD_NOMBRE') ?: 'bonappetit',
    ],
    'nucleo'         => dirname(__DIR__) . DIRECTORY_SEPARATOR . 'BonAppetit.exe',
    'inactividad_s'  => 15 * 60,  // RQF03: la sesion se cierra tras 15 minutos sin uso
];
