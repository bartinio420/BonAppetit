# Guía PHP de Bon Appetit (para explicar al profesor)

## 1. Idea en una frase
El navegador (HTML + JS) manda JSON a **una sola puerta, `public/api.php?accion=...`**. Esa puerta crea un objeto `Aplicacion`, que arma los
demás objetos, elige el controlador de la acción y responde JSON. Los controladores revisan el formato y los permisos, los **objetos del
modelo** aplican las reglas del negocio y los repositorios hacen el SQL (PDO → MySQL).
Solo el recomendador de IA está en C++ y PHP lo llama como un proceso externo.

```
Navegador ──JSON──> public/api.php ──> Aplicacion ──> Controlador ──> Autorizacion (¿puede?) ──> Cargo (permisos por clase)
                                           │              ├─> Validador (formato)
                                           │              ├─> Objetos del modelo (reglas: Pedido, Plato, Funcionario...)
                                           └─> Sesion     ├─> Repositorio ──> PDO ──> MySQL
                                                          └─> Nucleo ──proc_open──> BonAppetit.exe (C++)
```

## 2. Mapa de archivos (51 archivos, ~1.800 líneas sin contar las vacías)

| Archivo | Para qué sirve |
|---|---|
| `public/api.php` | La puerta de entrada (4 instrucciones): carga la autocarga, crea `Aplicacion` con la configuración y la pone a atender |
| `php/Aplicacion.php` | Controlador frontal: lee el JSON, crea los objetos, enruta con `match`, maneja los errores y responde |
| `php/autocarga.php` | Carga cada clase desde su archivo la primera vez que se usa (una clase por archivo; los cargos van juntos en `Cargo.php`) |
| `php/config.php` | Config de BD (variables de entorno o valores por defecto), ruta al .exe, inactividad 15 min |
| `php/Sesion.php` | Sesión del usuario: abrir, exigir (401/403) y cerrar. Única clase que toca `$_SESSION` |
| `php/Bd.php` | Conexión PDO única (Singleton con `??=`) |
| `php/ErrorApi.php` | Excepción con mensaje + código HTTP (la única que se muestra al usuario) |
| `php/Autorizacion.php` | Reglas "quién puede qué" en un solo lugar (401/403); le pregunta al `Cargo` del usuario |
| `php/Validador.php` | RUT (módulo 11), correo, clave, teléfono, fecha de nacimiento ≥18 años |
| `php/Nucleo.php` | Puente a C++ con `proc_open` (JSON por stdin/stdout) |
| `php/Instalador.php` + `instalar.php` | Crea BD, tablas, datos de ejemplo, usuarios de prueba (se puede repetir) |
| `php/modelo/*` | Los objetos del negocio, con sus datos y sus reglas (ver sección 4) |
| `php/repositorios/*` | Todo el SQL, uno por entidad: reciben y devuelven objetos del modelo. Base: `Repositorio` (transacciones) |
| `php/controladores/*` | Sesión, Perfil, Valoraciones, Recomendador, Personal, Solicitudes, Auditoría, Cocina, Menú (platos), Pedidos, Exportar, Carta |
| `php/probar.php` | Comprueba las reglas del modelo sin base de datos: `php php/probar.php` |

## 3. Recorrido de una petición
1. `api.php` crea `new Aplicacion($config)` y llama a `atender()`.
2. Cabeceras: `Content-Type: application/json`, `nosniff`, `no-store`. Los avisos de PHP van al log, no a la respuesta (romperían el JSON).
3. Crea `Sesion`: cookie `httponly` + `samesite=Strict`.
4. `leerDatos()`: si es POST **exige `Content-Type: application/json`** (415 si no) → defensa contra CSRF.
5. `despachar()` arma los objetos (inyección de dependencias a mano): la conexión, los repositorios, `Autorizacion` y los controladores,
   p. ej. `new ControladorPersonal($repoFuncionarios, $repoAuditoria, $autorizacion)`.
6. `match ($metodo . ' ' . $accion)` → revisa la sesión (`$sesion->exigir()`) y llama al controlador. Acción desconocida → 404.
7. El controlador pide los objetos al repositorio, llama a sus métodos (`$pedido->avanzar()`) y los vuelve a guardar.
8. `responder()` convierte la respuesta a JSON: los objetos del modelo dicen qué muestran con `jsonSerialize()`.
9. `ErrorApi` → se muestra el mensaje y su código. Cualquier otro `Throwable` → `error_log` y mensaje genérico 500 (no se filtra el detalle).

Los diagramas de secuencia muestran este recorrido, objeto por objeto, para cada acción.

Acciones (30): `GET alergenos, sesion, perfil, menu, yo, personal, solicitudes, cocina, auditoria, pedidos, platos-pedido, platos, exportar, carta` ·
`POST registro, login, logout, perfil, valorar, recomendar, entrenar, personal, personal-estado, solicitud, solicitud-resolver, cocina-validar, pedido, pedido-avanzar, plato, plato-estado`.

## 4. Conceptos de PHP / POO que usa (para decir en la exposición)
- **Tipos en todo**: las propiedades, los parámetros y lo que devuelve cada método llevan tipo; los archivos de entrada usan `declare(strict_types=1)`.
- **Objetos con datos y reglas**: `Pedido::avanzar()`, `Funcionario::desactivar()`, `SolicitudCambio::aprobar()`, `Valoracion::calificar()`.
  La regla vive en el objeto, no en el controlador: nadie puede dejar un pedido en un estado que no existe.
- **Encapsulamiento**: lo que puede cambiar es `private` y solo cambia por un método (`Funcionario::cambiar()`, que llama la solicitud al
  aprobarse); lo demás es `public readonly`.
- **Clases `final` y promoción de propiedades en el constructor** (`private RepositorioPlatos $platos`) — PHP 8.
- **Clase abstracta + polimorfismo**: `Cargo` define `puedeGestionarPersonal()` etc.; cada subclase sobreescribe lo que le toca. `Usuario` es
  abstracta: un `Cliente` y alguien del `Personal` responden distinto a `rol()`, `paginaInicio()` y `cargo()`.
- **Composición**: un `Pedido` tiene `ItemPedido`; una `SolicitudCambio`, su `Funcionario`; una `Valoracion`, su `Plato`; el `Personal`, su `Cargo`.
- **Enumeración con métodos**: `EstadoPedido::siguiente()` dice qué fase viene después (`Preparacion → Cocinando → Listo`).
- **Interfaz**: `JsonSerializable`, para que cada objeto decida qué datos salen al navegador.
- **Patrón Fábrica**: `Cargo::crear('Cocina')` devuelve la subclase correcta; `Credencial::nueva($clave)` crea la clave con su propia sal.
- **Patrón Repositorio**: el SQL vive solo en `repositorios/`; ningún controlador ve PDO.
- **Singleton**: `Bd::conexion()` reutiliza un solo PDO.
- **Herencia de excepciones**: `ErrorApi extends RuntimeException` con `public readonly int $http`.
- **`match`**, **`throw` como expresión** (`?? throw new ErrorApi(...)`), **operador nullsafe** (`$u->cargo()?->...`), **tipo de retorno `never`** (`responder()`).
- **Closures con `use`** dentro de `transaccion(function () use (...) {...})` y **funciones flecha** `fn(Plato $p) => $p->resumen()`.

## 5. Seguridad (lo que el profesor probablemente pregunte)
| Riesgo | Cómo se evita | Dónde |
|---|---|---|
| Inyección SQL | Siempre `prepare` + parámetros; `EMULATE_PREPARES=false` | `Bd.php`, repositorios |
| Pedir el cambio de un dato que no corresponde (p. ej. el cargo) | Lista blanca `CAMPOS_CAMBIABLES` + `in_array(..., true)` | `Funcionario` |
| Contraseñas | Sal aleatoria `random_bytes(16)` + `SHA-256(sal+clave)`, comparación con `hash_equals` (tiempo constante) | `Credencial` |
| Fijación de sesión | `session_regenerate_id(true)` al hacer login | `Sesion::abrir` |
| Robo de cookie / CSRF | `httponly`, `samesite=Strict`, exigir JSON en POST | `Sesion`, `Aplicacion::leerDatos` |
| Sesión olvidada | Cierra a los 15 min de inactividad (RQF03) | `Sesion::exigir` |
| Enumerar usuarios | Mensaje único "RUT o contraseña incorrectos" | `ControladorSesion::iniciar` |
| Suplantar a otro cliente | El `uid` sale de la sesión, **nunca** del navegador | `Aplicacion` → controladores |
| Inyección de comandos | `proc_open` con **arreglo** (sin shell) | `Nucleo.php` |
| Fuga de errores | Detalle a `error_log`, al usuario mensaje genérico | `Aplicacion::atender` |
| Permisos | Se revisan **en el servidor** en cada acción (el menú del navegador es solo cosmético) | `Autorizacion` + `Cargo` |
| Código dentro de un nombre o un comentario (XSS, fórmulas de Excel) | La página lo escribe siempre como texto (`textContent`); al exportar se escapa y la celda que Excel ejecutaría se marca como texto | `el()` en `pantalla.js`, `Reporte` en `admin.js` |
| Doble clic / carreras | `UPDATE ... WHERE estado = ?` evita saltarse una fase | `RepositorioPedidos::guardarEstado` |

## 6. Transacciones (todo o nada)
`Repositorio::transaccion(callable)`: `beginTransaction` → ejecuta → `commit`; si falla → `rollBack` y relanza. Si ya hay una abierta, se suma a ella.
Se usa en: registrar cliente, guardar el perfil, crear pedido, validar alérgenos, registrar funcionario (cuenta + ficha + auditoría),
activar o desactivar, y pedir o resolver una solicitud.

## 7. Reglas de negocio importantes (y en qué clase están)
- **Roles**: `Cliente` / `Personal`. Dentro de Personal, el **Cargo** (Administrador, RRHH, Jefe de local, Garzón, Cocina, Cajero, Operador food truck).
- Solo **Administrador y RRHH** gestionan personal; solo **Administrador** ve auditoría, exporta y entrena el modelo; solo **Cocina** valida alérgenos y avanza pedidos (`Cargo`).
- Nombres, apellidos, género y RUT **solo cambian con solicitud aprobada** (`SolicitudCambio::aprobar`); todo queda en `auditoria`.
- No se puede desactivar la **propia cuenta** ni al **último administrador activo** (`Funcionario::desactivar`). Un funcionario desactivado no existe para el sistema: `RepositorioUsuarios` filtra `f.activo = 1`, así que tampoco sirve la sesión que tuviera abierta.
- Pedidos: flujo `Preparacion → Cocinando → Listo` (`EstadoPedido`). El pedido copia el precio del momento (`ItemPedido`). Solo se puede **calificar** un plato de un pedido propio ya `Listo`.
- Alergias: el cliente debe marcar alergias **o** "No tengo alergias" (obligatorio decidir, no ambas) (`Preferencias::declarar`).
- Carta: muestra los alérgenos de cada plato y avisa «sin confirmar por Cocina» mientras Cocina no lo valide (`Plato::enCarta`).
- RUT: se guarda siempre como `12345678-K` (`normalizarRut`) y se valida con **módulo 11** (`Validador`).

## 8. Puente PHP → C++ (`Nucleo.php`)
`proc_open([$exe, $comando], ...)` → escribe JSON en stdin → lee JSON de stdout → `json_decode`. Pasa credenciales de BD por variables de entorno
(`BONAPPETIT_BD_*`). Comandos: `recomendar` y `entrenar` (y `vectores`, para comparar el modelo BPR con Python). Si el C++ responde `ok:false`, PHP lo convierte en `ErrorApi`
(o, si fue una falla interna, en el mensaje genérico 500 y el detalle queda en el log).

## 9. Demo rápida (Windows)
```powershell
.\iniciar-mysql.bat                 # deja la ventana abierta
php php/instalar.php                # crea BD + usuarios de prueba
php php/probar.php                  # comprueba las reglas del modelo
php -S localhost:8000 -t public     # abre http://localhost:8000/login.html
```
Usuarios: `personal/personal123` (Administrador), `rrhh/rrhh12345` (Garzón; el usuario se llama rrhh), `cocina/cocina123`, `cliente/cliente123`.
Prueba por consola: `curl -X POST "http://localhost:8000/api.php?accion=login" -H "Content-Type: application/json" -d "{\"usuario\":\"cliente\",\"clave\":\"cliente123\"}"`

## 10. Preguntas probables y qué responder
- **¿Por qué una sola puerta `api.php`?** Un único lugar (`Aplicacion`) para sesión, CSRF, cabeceras y manejo de errores; los formularios no tocan la BD.
- **¿Por qué validar en PHP si ya valida el JS?** El JS es comodidad; el cliente puede saltárselo. "El servidor es quien manda".
- **¿Por qué repositorios?** Separar SQL de reglas de negocio; cambiar la BD toca un solo lugar.
- **¿Por qué objetos y no arreglos?** Un arreglo acepta cualquier cosa; a un `Pedido` solo se le agregan platos (de 1 a 20 de cada uno) y se le avanza de fase. La regla se escribe una vez, en su clase, y se prueba sin base de datos (`probar.php`).
- **¿Por qué SHA-256 con sal y no `password_hash`?** Es la fórmula con la que ya están guardadas las cuentas. Reconocer la limitación: `password_hash` (bcrypt/argon2) es más lento de atacar y más seguro; sería la mejora, y se cambia en una sola clase, `Credencial`.
- **¿Qué pasa si falla a mitad de crear un pedido?** `rollBack`: no queda un pedido sin ítems.
- **¿Cómo agrego un cargo nuevo?** Una clase `final class X extends Cargo` en `modelo/Cargo.php` + añadirla a `Cargo::todos()`.

## 11. Para tener claro antes de exponer
- `Aplicacion` crea todos los repositorios y controladores en cada petición, aunque use uno. Es barato: se abre una sola conexión y ninguno consulta la base hasta que se le pide algo.
- `RepositorioSolicitudes` y `RepositorioValoraciones` reutilizan `COLUMNAS` y `armar()` de `RepositorioFuncionarios` y `RepositorioPlatos`: así cada objeto se arma igual en todas partes.
- `Plato`, `Preferencias` y `Valoracion` existen también en C++ (`src/modelo/`). No son las mismas clases: cada programa tiene las suyas y lo que comparten son las tablas de MySQL.
- El "Excel" que exporta `admin.html` es una tabla HTML con extensión `.xls`: se abre bien, aunque Excel puede avisar que el formato no coincide con la extensión. El PDF sale del diálogo de impresión del navegador ("Guardar como PDF").
- El JavaScript también está en clases: `Pantalla` es la base, cada página tiene su subclase y `Api` es la única que llama al servidor.
