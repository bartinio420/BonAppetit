<?php
// Uso:  php php/instalar.php   (crea la base bonappetit, las tablas, los alergenos, el menu y los usuarios de prueba)
declare(strict_types=1);
require __DIR__ . '/autocarga.php';
(new Instalador((require __DIR__ . '/config.php')['bd']))->correr();
echo "Listo: base de datos instalada.\n";
