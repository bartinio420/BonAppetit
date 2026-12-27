# Bon Appetit

HTML + CSS + JavaScript (formularios y validación) → PHP → MySQL. Todo el sistema es PHP; **solo el recomendador
(recomendar y entrenar el modelo de IA) está en C++**. Sin frameworks.

```
public/  una página HTML y una clase JavaScript por pantalla, css/estilos.css (colores del logo) y api.php (puerta de entrada)
         js/pantalla.js (Pantalla, PantallaConSesion, BarraLateral, VistaPlato), js/api.js (Api), js/validacion.js (Validador, Formulario)
php/     Aplicacion (crea los objetos y elige el controlador), Sesion, Autorizacion (quien puede hacer que), Validador, Bd (PDO),
         Nucleo (puente a C++), autocarga.php (una clase por archivo), Instalador + esquema.sql/datos.sql/carta.sql
         controladores/  uno por tema: Sesion, Perfil, Carta, Pedidos, Valoraciones, Recomendador, Cocina, Menu, Personal, Solicitudes,
                         Auditoria, Exportar
         modelo/         los objetos del negocio con sus reglas: Usuario (Cliente, Personal), Cargo (7 subclases), Plato, Pedido,
                         Valoracion, Preferencias, Funcionario, SolicitudCambio...
         repositorios/   todo el SQL: reciben y devuelven objetos del modelo
src/     C++ del recomendador: Programa (main.cpp), ControladorRecomendador, Recomendador (filtro duro), ModeloIA (orden entrenable),
         ModeloBPR (afinidad con el modelo entrenado en ia/)
         y la lectura del menú, perfiles y valoraciones
```

PHP hace todo: login, sesión, cuentas, alergias, calificaciones, personal, cocina, pedidos y la instalación de la base.
El C++ (`BonAppetit.exe recomendar|entrenar|vectores`, JSON por stdin/stdout) solo genera y entrena las recomendaciones.

## Puesta en marcha (Windows)

1. `iniciar-mysql.bat` (deja la ventana abierta).
2. `compilar.bat` → genera `BonAppetit.exe` (el recomendador).
3. `php php/instalar.php` (crea la base `bonappetit`, tablas, alérgenos, menú y usuarios de ejemplo; en una base ya existente
   con el esquema viejo hay que hacer antes `DROP DATABASE bonappetit;`).
4. Necesita PHP 8.1+ con `pdo_mysql`: `php -S localhost:8000 -t public` y abrir http://localhost:8000/login.html

Usuarios de prueba: `personal` / `personal123` (Administrador: entrena el modelo en `admin.html` y administra el personal en
`personal.html`), `cocina` / `cocina123` (Cocina), `rrhh` / `rrhh12345` (Garzón, aunque el usuario se llame así), `caja` / `caja12345` (Cajero: `caja.html`), `cliente` / `cliente123`.
En una base ya creada basta repetir `php php/instalar.php`: agrega las tablas nuevas y las fichas de los usuarios de prueba.

`php php/probar.php` comprueba las reglas de los objetos del modelo (no necesita la base de datos).
Los diagramas están en `Diagramas/`, en draw.io y en imagen:
- Clases: `BonAppetit_POO_v2.drawio` (8 hojas de clases y 3 de flujo) y `Clases/`.
- Secuencia: `Secuencia/` (34 diagramas).
- Base de datos: `Base_de_Datos/` (entidad-relación y modelo relacional).

El plan del proyecto es `PMP_Bon_Appetit_v3.docx`, en la raíz del repositorio.

## Administración de personal

`personal.html` → `api.php` → `Aplicacion` → `ControladorPersonal` / `ControladorSolicitudes` / `ControladorAuditoria` (validan el formato
y revisan permisos con `Autorizacion`) → objetos del modelo (aplican las reglas) → repositorios (guardan en MySQL).
- `Cargo` (clase abstracta): `Administrador`, `RecursosHumanos`, `JefeDeLocal`, `Garzon`, `Cocina`, `Cajero`, `OperadorFoodTruck`.
  Cada una decide si puede gestionar personal, ver la auditoría, exportar, entrenar el modelo, validar alérgenos, crear o avanzar pedidos
  (`RepositorioUsuarios` devuelve un `Cliente` o un `Personal` con su `Cargo`).
- `Funcionario` (ficha) + `SolicitudCambio`: nombres, apellidos, género y RUT solo cambian cuando Administrador o RR. HH. aprueba.
- Reglas: no se puede desactivar la propia cuenta ni al último administrador activo; un funcionario desactivado no inicia sesión;
  toda acción queda en `auditoria` (solo la ve el Administrador).
Variables de conexión: `BONAPPETIT_BD_HOST`, `_PUERTO`, `_USUARIO`, `_CLAVE`, `_NOMBRE` (las usan PHP y C++).

## Cómo recomienda la IA

1. **Filtro duro** (`Recomendador::cumple`, no lo salta el modelo): plato no disponible, **contiene un alérgeno del cliente**,
   **el cliente lo calificó con 1 o 2** (`Valoracion::RECHAZO_MAXIMO`), Cocina aún no lo validó, vegetariano / sin gluten / tipo.
2. **Orden** (`ModeloIA`): puntaje 0–1 = pesos × (popularidad, calidad promedio, afinidad con lo que el cliente calificó,
   sentimiento de los comentarios). La **afinidad** la calcula `ModeloBPR`, el modelo entrenado en Python con las calificaciones de
   Food.com (`../ia/modelo/`): reconoce los ingredientes del nombre y la descripción del plato con `diccionario_es.json` (español → inglés)
   y compara el plato con los que el cliente calificó. Un plato sin ingredientes reconocibles queda neutro (0,5).

Si el modelo no reconoce un plato nuevo, se agrega su ingrediente a `../ia/modelo/diccionario_es.json` (no hay que recompilar).
Si faltan los archivos del modelo, el recomendador sigue funcionando con un parecido simple. `BONAPPETIT_MODELO` cambia la carpeta.
`ia/comparar_cpp.py` muestra qué entendió el modelo de cada plato y comprueba que C++ da los mismos puntajes que Python.

**Entrenar:** los clientes califican en `calificar.html` (tabla `valoraciones`); el Administrador pulsa *Entrenar modelo*
(o `echo {} | BonAppetit.exe entrenar`). Ajusta los pesos por descenso de gradiente y aprende el vocabulario
positivo/negativo de los comentarios; se guarda en la tabla `modelo_ia`. Necesita al menos 5 valoraciones.

La matriz plato × alérgeno cargada (`php/datos.sql`) es **de ejemplo**: la debe validar cocina. Mientras tanto, la carta muestra los
alérgenos con el aviso «sin confirmar por Cocina» y el recomendador no ofrece el plato.

## Pedidos

`pedidos.html` (todos los roles ven el flujo Preparación → Cocinando → Listo). El cliente ve su **código** en la barra lateral y el personal
(menos Cocina) lo escribe al crear el pedido; solo Cocina avanza cada pedido; el cliente solo ve los pedidos con su código y
califica los platos de pedidos Listo. `caja.html` (Cajero y Administrador) cobra
pedidos una sola vez cada uno, calcula el vuelto y muestra las ventas del día (`ControladorCaja`). `admin.html` (Administrador) exporta pedidos, calificaciones, personal y platos a Excel o PDF,
y administra el menú: crear, editar y dar de baja platos (`ControladorMenu`). Dar de baja no borra el plato. Si cambia su nombre, descripción o
marcas, Cocina debe validarlo otra vez. La foto de un plato nuevo se copia a mano en `public/img/platos/<id>.jpg`.
Tras actualizar hay que repetir `php php/instalar.php` (agrega `pedidos.cliente_id`).
