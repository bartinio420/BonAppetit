<?php
// Comprueba las reglas de los objetos del modelo, sin base de datos.  Uso:  php php/probar.php
declare(strict_types=1);
require __DIR__ . '/autocarga.php';

$fallas = 0;
$comprobar = function (string $que, bool $bien) use (&$fallas): void {
    if (!$bien) {
        $fallas++;
        echo "FALLA: $que\n";
    }
};
/** Codigo HTTP del ErrorApi que lanza la accion, o 0 si no lanza. */
$error = function (callable $accion): int {
    try {
        $accion();
        return 0;
    } catch (ErrorApi $e) {
        return $e->http;
    }
};

$plato = new Plato(7, 'Lomo', '', 'Fondo', 9000, false, true, 0, true, [1], null, '', '');
$admin = new Personal(1, '11111111-1', 'Ana', null, new Administrador);
$ficha = fn(int $usuarioId, Cargo $cargo) => new Funcionario(5, $usuarioId, 'Eva', 'Soto', '12345678-5', '1990-01-01', '', '', 'Otro', '', $cargo);

// Pedido: cantidades, fases y copia del precio
$pedido = new Pedido(0, 4, 'Cliente');
$comprobar('la cantidad va de 1 a 20', $error(fn() => $pedido->agregarItem($plato, 0)) === 400 && $error(fn() => $pedido->agregarItem($plato, 21)) === 400);
$pedido->agregarItem($plato, 2);
$comprobar('el pedido copia el precio del plato', array_values($pedido->items())[0]->precioUnitario === 9000);
$pedido->avanzar();
$pedido->avanzar();
$comprobar('Preparacion -> Cocinando -> Listo', $pedido->estado() === EstadoPedido::Listo);
$comprobar('un pedido listo no avanza', $error(fn() => $pedido->avanzar()) === 409);
$comprobar('un pedido cancelado no avanza', $error(fn() => (new Pedido(1, 4, '', EstadoPedido::Cancelado))->avanzar()) === 409);

// Pago: el total sale del pedido, el efectivo debe alcanzar y solo el cajero o el administrador cobran
$comprobar('el total suma cantidad por precio', $pedido->total() === 18000);
$comprobar('el efectivo debe alcanzar', $error(fn() => Pago::cobrar($pedido, MedioPago::Efectivo, 17999)) === 400
    && $error(fn() => Pago::cobrar($pedido, MedioPago::Efectivo, null)) === 400);
$comprobar('calcula el vuelto', Pago::cobrar($pedido, MedioPago::Efectivo, 20000)->vuelto() === 2000);
$comprobar('con tarjeta no hay vuelto', Pago::cobrar($pedido, MedioPago::Debito, 50000)->vuelto() === 0);
$comprobar('un pedido cancelado no se cobra', $error(fn() => Pago::cobrar(new Pedido(1, 4, '', EstadoPedido::Cancelado), MedioPago::Debito, null)) === 409);
$comprobar('solo Cajero y Administrador cobran', array_map(fn(Cargo $c) => $c->nombre(),
    array_values(array_filter(Cargo::todos(), fn(Cargo $c) => $c->puedeCobrar()))) === ['Administrador', 'Cajero']);

// Plato: queda validado por quien lo reviso, y la carta dice si Cocina confirmo los alergenos
$comprobar('la carta avisa que faltan por confirmar', $plato->enCarta()['alergenos'] === [1] && $plato->enCarta()['validado'] === false);
$plato->validar([2, 3], new Personal(9, '', 'Coci', null, new Cocina));
$comprobar('validar guarda los alergenos y al validador', $plato->alergenos() === [2, 3] && $plato->validadoPor() === 9);
$comprobar('la carta muestra los alergenos confirmados', $plato->enCarta()['alergenos'] === [2, 3] && $plato->enCarta()['validado'] === true);

// Menu: editar la receta obliga a Cocina a validar otra vez; cambiar el precio o la categoria, no
$comprobar('cambiar el precio conserva la validacion', $plato->editar('Lomo', '', 'Fondo', 9500, false, true)->validadoPor() === 9);
$comprobar('cambiar la receta quita la validacion', $plato->editar('Lomo', 'con mani', 'Fondo', 9000, false, true)->validadoPor() === null
    && $plato->editar('Lomo', '', 'Fondo', 9000, true, true)->validadoPor() === null);
$comprobar('editar conserva los alergenos', $plato->editar('Lomo', 'con mani', 'Fondo', 9000, false, true)->alergenos() === [2, 3]);
$comprobar('un plato nuevo parte sin validar', Plato::nuevo('Sopa', '', 'Entrada', 3000, true, true)->validadoPor() === null);
$comprobar('solo el Administrador modifica el menu', array_map(fn(Cargo $c) => $c->nombre(),
    array_values(array_filter(Cargo::todos(), fn(Cargo $c) => $c->puedeAdministrarMenu()))) === ['Administrador']);

// Valoracion
$valoracion = new Valoracion(4, $plato);
$comprobar('la nota va de 1 a 5', $error(fn() => $valoracion->calificar(0, '')) === 400 && $error(fn() => $valoracion->calificar(6, '')) === 400);
$comprobar('el comentario tiene hasta 500 caracteres', $error(fn() => $valoracion->calificar(5, str_repeat('ñ', 501))) === 400
    && $error(fn() => $valoracion->calificar(5, str_repeat('ñ', 500))) === 0);

// Preferencias: hay que decidir sobre las alergias
$comprobar('obliga a marcar alergias o "No tengo alergias"', $error(fn() => Preferencias::declarar([])) === 400
    && $error(fn() => Preferencias::declarar(['alergias' => [1], 'sinAlergias' => true])) === 400);
$comprobar('las alergias quedan sin repetir', Preferencias::declarar(['alergias' => ['2', 2, 3]])->alergias === [2, 3]);

// Funcionario: no se desactiva a si mismo ni al ultimo administrador
$comprobar('nadie desactiva su propia cuenta', $error(fn() => $ficha(1, new Garzon)->desactivar($admin, 2)) === 403);
$comprobar('queda al menos un administrador', $error(fn() => $ficha(2, new Administrador)->desactivar($admin, 1)) === 409);
$garzon = $ficha(2, new Garzon);
$garzon->desactivar($admin, 1);
$comprobar('un garzon si se puede desactivar', !$garzon->estaActivo());

// Solicitud: la ficha cambia solo al aprobarla, y una sola vez
$f = $ficha(2, new Garzon);
$comprobar('el dato nuevo debe ser distinto', $error(fn() => $f->solicitarCambio('nombres', 'Eva', 'motivo')) === 400);
$comprobar('el cargo no se cambia por solicitud', $error(fn() => $f->solicitarCambio('cargo', 'Administrador', 'motivo')) === 400);
$solicitud = $f->solicitarCambio('nombres', 'Evelyn', 'motivo');
$comprobar('pedir el cambio no cambia la ficha', $f->dato('nombres') === 'Eva');
$solicitud->aprobar();
$comprobar('aprobar cambia la ficha', $f->dato('nombres') === 'Evelyn' && $solicitud->estado() === 'Aprobada');
$comprobar('una solicitud se resuelve una sola vez', $error(fn() => $solicitud->rechazar()) === 409);

// Usuario, Cargo y Credencial
$comprobar('cada usuario abre su pagina', (new Cliente(4, '', '', null))->paginaInicio() === 'carta.html'
    && $admin->paginaInicio() === 'pedidos.html' && (new Personal(9, '', '', null, new Cocina))->paginaInicio() === 'cocina.html'
    && (new Personal(9, '', '', null, new Cajero))->paginaInicio() === 'caja.html');
$comprobar('solo el Administrador exporta y entrena', array_map(fn(Cargo $c) => $c->nombre(),
    array_values(array_filter(Cargo::todos(), fn(Cargo $c) => $c->puedeExportar() || $c->puedeEntrenar()))) === ['Administrador']);
$comprobar('cada cargo se crea por su nombre', array_map(fn(Cargo $c) => Cargo::crear($c->nombre())::class, Cargo::todos())
    === array_map(fn(Cargo $c) => $c::class, Cargo::todos()));
$credencial = Credencial::nueva('clave1234');
$comprobar('la clave se comprueba con su sal', $credencial->coincide('clave1234') && !$credencial->coincide('clave1235')
    && $credencial->hash !== Credencial::nueva('clave1234')->hash);

echo $fallas ? "$fallas fallas\n" : "Listo: todas las reglas se cumplen.\n";
exit($fallas ? 1 : 0);
