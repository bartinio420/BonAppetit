# Modelo de clases

## Dónde está cada concepto de POO

| Concepto | Dónde se ve |
|---|---|
| Abstracción | `Plato` y `Establecimiento` son clases abstractas (tienen métodos virtuales puros) |
| Herencia | `Entrada`, `Fondo`, `Postre`, `Bebida` heredan de `Plato`. `Restaurante` y `FoodTruck` heredan de `Establecimiento`. `Cliente` y `Personal` heredan de `Usuario` |
| Polimorfismo | `plato.categoria()`, `plato.minutosPreparacion()`, `local.usaMesas()`, `usuario.paginaInicio()`: el código que los llama no sabe qué subclase es |
| Encapsulamiento | Atributos privados. El estado de `Pedido` y `Mesa` solo cambia con `avanzar()`, `cancelar()`, `ocupar()`, `reservar()`, `liberar()`, que validan la regla |
| Composición | Un `Pedido` contiene sus `ItemPedido` |
| Plantillas | `Repositorio<T>` es la interfaz genérica de acceso a datos |
| Controlador (GRASP) | Cada pantalla tiene su controlador (`ControladorPedidos`, `ControladorPlatos`, ...). Recibe la operación del sistema y coordina modelo y repositorios |
| Singleton | `BaseDatos::instancia()` (una sola conexión a MySQL) |
| Factory Method | `FabricaPlatos::crear(categoria, datos)` y `crearEstablecimiento(tipo, ...)` |
| RAII | `Consulta` libera el resultado de MySQL en su destructor. Se usa `std::unique_ptr` en vez de `new`/`delete` |
| Excepciones | Las reglas rotas lanzan `std::logic_error` / `std::invalid_argument` y la API las convierte en un mensaje para la interfaz |

## Clases (en texto)

1. **Plato** (abstracta) — `src/modelo/Plato.h`
   - Atributos: id, nombre, descripcion, precio, vegetariano, sinGluten, picante (0 a 3), disponible
   - Métodos virtuales puros: `categoria()`, `minutosPreparacion()`
   - Subclases: **Entrada**, **Fondo**, **Postre**, **Bebida**
   - **FabricaPlatos**: crea la subclase que corresponde según la categoría

2. **Establecimiento** (abstracta) — `src/modelo/Establecimiento.h`
   - Atributos: id, nombre, direccion
   - Métodos virtuales puros: `tipo()`, `usaMesas()`
   - Subclases: **Restaurante** (usa mesas), **FoodTruck** (no usa mesas)

3. **Mesa** — `src/modelo/Mesa.h`
   - Atributos: id, localId, numero, capacidad, estado (`Libre`, `Ocupada`, `Reservada`)
   - Métodos: `ocupar()`, `reservar()`, `liberar()`

4. **Pedido** — `src/modelo/Pedido.h`
   - Atributos: id, localId, mesaId (0 = para llevar), cliente, estado, creado, items
   - Métodos: `agregarItem(plato, cantidad)`, `total()`, `avanzar()`, `cancelar()`, `estaActivo()`
   - Estados: Pendiente → En preparacion → Listo → Entregado → Pagado (o Cancelado)
   - Contiene muchos **ItemPedido**: platoId, nombrePlato, cantidad, precioUnitario, nota, `subtotal()`

5. **BaseDatos** (Singleton) y **Consulta** — `src/datos/BaseDatos.h` (MySQL)
   - `abrir(ConfiguracionBd)`, `crearTablas()`, `cargarDatosIniciales()`, `ejecutar(sql)`
   - `Consulta`: `enlazar()`, `siguiente()`, `entero()`, `texto()`

6. **Repositorio\<T\>** (interfaz) — `src/datos/Repositorio.h`
   - `listar()`, `buscar(id)`, `guardar(entidad)`, `eliminar(id)`
   - Implementaciones: **RepositorioPlatos**, **RepositorioLocales**, **RepositorioMesas**, **RepositorioPedidos**

7. **Recomendador** — `src/servicio/Recomendador.h`
   - Recibe el menú y las **Preferencias** del cliente (vegetariano, sinGluten, picanteMaximo, presupuesto, categoria)
   - Descarta los platos que no cumplen y ordena el resto por puntaje (popularidad, presupuesto, picante)
   - Devuelve una lista de **Recomendacion** (plato, puntaje, motivos)

8. **Controladores** (GRASP Controlador) — `src/controladores/`
   - Son el primer objeto, después de la interfaz, que recibe una operación del sistema
   - No guardan datos propios: reciben los repositorios por el constructor y coordinan
   - **ControladorPedidos**: `crear()`, `avanzar()`, `cancelar()`, `listarPorLocal()`. Ocupa y libera la mesa
   - **ControladorPlatos**: `crear()`, `actualizar()`, `eliminar()`, `listar()`. Usa `FabricaPlatos`
   - **ControladorMesas**: `listarPorLocal()`, `cambiarEstado()`
   - **ControladorLocales**: `listar()`, `buscar()`, `resumen()` (números de Inicio)
   - **ControladorRecomendador**: `recomendar(preferencias)`. Tiene un `Recomendador` adentro
   - `NoEncontrado` (`Errores.h`): excepción cuando algo no existe

9. **ServidorApi** — `src/api/ServidorApi.h`
   - Recibe los cinco controladores por el constructor
   - Publica las rutas `/api/...`, convierte JSON ↔ objetos y sirve la carpeta `web/`
   - No tiene reglas del negocio

## Relaciones

1. Establecimiento 1 — * Mesa
2. Establecimiento 1 — * Pedido
3. Mesa 1 — * Pedido (un pedido para llevar no tiene mesa)
4. Pedido 1 — * ItemPedido (composición)
5. ItemPedido * — 1 Plato
6. ServidorApi usa los 5 controladores
7. Los controladores usan los repositorios y el modelo (ControladorRecomendador contiene un Recomendador)
8. Los repositorios usan BaseDatos / Consulta

## Dónde se instancian los objetos

1. `main.cpp` instancia todo al partir, en este orden:
   1. `BaseDatos::instancia()` (Singleton)
   2. Los 4 repositorios: `RepositorioLocales repoLocales;` ...
   3. Los 5 controladores, pasándoles los repositorios: `ControladorPedidos controladorPedidos(repoLocales, repoMesas, repoPlatos, repoPedidos);`
   4. `ServidorApi servidor("web", puerto, controladorLocales, ...);`
2. Los controladores instancian los objetos del modelo en cada operación:
   - `Pedido pedido(local->id(), mesaId, cliente);` en `ControladorPedidos::crear()`
   - `FabricaPlatos::crear(categoria, datos)` en `ControladorPlatos::crear()` → `std::make_unique<Fondo>(datos)`, etc.
3. Los repositorios instancian los objetos al leer la base de datos: `std::make_unique<Mesa>(...)`, `std::make_unique<Pedido>(...)`, `FabricaPlatos::crear(...)`

## Ejemplo: qué pasa al crear un pedido

1. `app.js` envía `POST /api/pedidos` con local, mesa y platos
2. `ServidorApi` convierte el JSON en una lista de `LineaPedido` y llama a `ControladorPedidos::crear()`
3. El controlador busca el local; si es food truck (`usaMesas()` = false) el pedido queda para llevar
4. Busca la mesa y llama a `mesa->ocupar()` (si ya está ocupada, la mesa lanza el error)
5. Instancia `Pedido pedido(...)` y por cada línea llama a `pedido.agregarItem(plato, cantidad)`
6. `RepositorioPedidos::guardar()` lo guarda en una transacción y `RepositorioMesas::guardar()` actualiza la mesa
7. `ServidorApi` convierte el pedido a JSON y la interfaz lo muestra en Pendiente

## Tablas de la base de datos

| Tabla | Columnas |
|---|---|
| `locales` | id, nombre, tipo, direccion |
| `mesas` | id, local_id → locales, numero, capacidad, estado |
| `platos` | id, nombre, descripcion, categoria, precio, vegetariano, sin_gluten, picante, disponible |
| `pedidos` | id, local_id → locales, mesa_id → mesas (puede ser nulo), cliente, estado, creado |
| `pedido_items` | id, pedido_id → pedidos, plato_id → platos, cantidad, precio_unitario, nota |

## Rutas de la API

| Método y ruta | Qué hace |
|---|---|
| GET `/api/locales` | Lista los locales |
| GET `/api/resumen?local=1` | Números de la pantalla de inicio |
| GET / POST `/api/platos` | Lista el menú / agrega un plato |
| PUT / DELETE `/api/platos/{id}` | Edita / elimina un plato |
| GET `/api/mesas?local=1` | Mesas de un local |
| PUT `/api/mesas/{id}/estado` | Reserva o libera una mesa |
| GET `/api/pedidos?local=1` | Pedidos de un local |
| POST `/api/pedidos` | Crea un pedido |
| PUT `/api/pedidos/{id}/avanzar` | Pasa el pedido al estado siguiente |
| PUT `/api/pedidos/{id}/cancelar` | Cancela el pedido |
| POST `/api/recomendar` | Recomienda platos según las preferencias |

## Login y roles

1. **Usuario** (abstracta) — `src/modelo/Usuario.h`
   - Atributos: id, usuario, nombre
   - Métodos virtuales puros: `rol()`, `paginaInicio()`, `esPersonal()`
   - Subclases: **Cliente** (va a `cliente.html`, solo ve el menú) y **Personal** (va a `index.html`, ve todo)
   - `crearUsuario(rol, ...)`: Factory Method
2. **RepositorioUsuarios** — `buscar(id)`, `buscarPorCredenciales(usuario, clave)`. La clave se guarda como `SHA2(sal + clave)` en MySQL
3. **ControladorSesion** — `iniciar(usuario, clave)`, `usuarioDe(token)`, `cerrar(token)`
4. **ServidorApi::autorizar()** — corre antes de cada petición: sin sesión redirige a `login.html` (o 401 en la API); un cliente que pide algo del personal vuelve a su `paginaInicio()` (o 403)

| Tabla | Columnas |
|---|---|
| `usuarios` | id, usuario (único), nombre, rol (`Cliente` / `Personal`), sal, clave_hash |

| Método y ruta | Qué hace |
|---|---|
| POST `/api/login` | Valida usuario y clave, deja la cookie `sesion` y responde a qué página ir |
| POST `/api/logout` | Cierra la sesión |
| GET `/api/sesion` | Nombre y rol del usuario conectado |
