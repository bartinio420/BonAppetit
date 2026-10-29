# Bon Appetit

HTML + CSS + JavaScript (formularios y validación) → PHP → MySQL, con el núcleo orientado a objetos en C++.
Sin frameworks.

```
public/  formularios HTML, css/estilos.css (colores del logo), js/ (validación) y api.php (puerta de entrada)
php/     controladores PHP (Sesion, Perfil, Valoraciones, Recomendador), Validador, Bd (PDO), Nucleo (puente a C++)
src/     C++ según los diagramas de clase (modelo, datos/Repositorios, servicio, controladores)
```

PHP guarda en MySQL lo que llena el usuario (cuenta, alergias, preferencias, calificaciones y comentarios).
El C++ (`BonAppetit.exe <comando>`, JSON por stdin/stdout) verifica el login y genera/entrena las recomendaciones.

## Puesta en marcha (Windows)

1. `iniciar-mysql.bat` (deja la ventana abierta).
2. `compilar.bat` → genera `BonAppetit.exe`.
3. `BonAppetit.exe instalar` (crea la base `bonappetit`, tablas, alérgenos y menú de ejemplo; en una base ya existente
   con el esquema viejo hay que hacer antes `DROP DATABASE bonappetit;`).
4. Necesita PHP 8.1+ con `pdo_mysql`: `php -S localhost:8000 -t public` y abrir http://localhost:8000/login.html

Usuarios de prueba: `personal` / `personal123` (entrena el modelo en `admin.html`), `cliente` / `cliente123`.
Variables de conexión: `BONAPPETIT_BD_HOST`, `_PUERTO`, `_USUARIO`, `_CLAVE`, `_NOMBRE` (las usan PHP y C++).

## Cómo recomienda la IA

1. **Filtro duro** (`Recomendador::cumple`, no lo salta el modelo): plato no disponible, **contiene un alérgeno del cliente**,
   **el cliente lo calificó con 1 o 2** (`Valoracion::RECHAZO_MAXIMO`), vegetariano / sin gluten / picante / presupuesto / tipo.
2. **Orden** (`ModeloIA`): puntaje 0–1 = pesos × (popularidad, calidad promedio, afinidad con lo que el cliente calificó,
   sentimiento de los comentarios).

**Entrenar:** los clientes califican en `calificar.html` (tabla `valoraciones`); el personal pulsa *Entrenar modelo*
(o `echo {} | BonAppetit.exe entrenar`). Ajusta los pesos por descenso de gradiente y aprende el vocabulario
positivo/negativo de los comentarios; se guarda en la tabla `modelo_ia`. Necesita al menos 5 valoraciones.

La matriz plato × alérgeno cargada (`BaseDatos::cargarDatosIniciales`) es **de ejemplo**: la debe validar cocina.
