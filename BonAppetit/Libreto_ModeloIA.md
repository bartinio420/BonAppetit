# Libreto: cómo funciona `ModeloIA.cpp`

Archivo: `src/servicio/ModeloIA.cpp` (y su `.h`). Duración sugerida: 5 a 7 minutos.
Lo que está entre comillas es para decirlo en voz alta; lo demás son apoyos para ti.

---

## 1. Apertura (30 s)

> "El recomendador de Bon Appetit tiene dos partes. La primera, `Recomendador`, decide **qué platos puede ver** el cliente: filtra alergias, preferencias, platos que calificó con 1 o 2 y platos que Cocina no validó. La segunda, `ModeloIA`, decide **en qué orden** se los mostramos. Hoy les explico esa segunda parte."

Idea clave para repetir: **el modelo solo ordena; nunca decide la seguridad.** Las alergias las filtra el `Recomendador` antes de que el modelo vea el plato.

---

## 2. Qué es (30 s)

> "`ModeloIA` es una regresión lineal hecha a mano, sin librerías externas. Para cada plato y cada cliente calcula un número entre 0 y 1: cuánto creemos que le va a gustar. Ese número, multiplicado por 100, es el 'Afinidad %' que ve el cliente."

La fórmula (función `puntuar`):

```
puntaje = sesgo
        + w1 × popularidad
        + w2 × calidad
        + w3 × afinidad
        + w4 × sentimiento        (resultado limitado a 0–1)
```

Los `w` son los **pesos**. Lo que "aprende" el modelo son esos pesos y un vocabulario de palabras.

---

## 3. Las cuatro señales (2 min)

> "Cada plato se describe con cuatro señales, todas entre 0 y 1."

| Señal | Qué mide | Cómo se calcula | Función |
|---|---|---|---|
| **Popularidad** | Cuánto se pide | Veces pedido ÷ veces del plato más pedido | `senales` |
| **Calidad** | Nota media de los clientes | Promedio de estrellas, con suavizado | `calidad` |
| **Afinidad** | Qué tanto se parece a lo que **ese cliente** calificó bien | Modelo BPR entrenado con Food.com: compara los ingredientes del plato con los de los platos que calificó | `afinidadBpr` + `ModeloBPR` |
| **Sentimiento** | Tono de los comentarios | Palabras buenas o malas, mezcladas con las estrellas | `sentimientoPlato` |

**Detalles que conviene saber decir:**

- **Calidad con suavizado.** Empieza con "dos votos de nota 3" (neutro). Así, un solo 5 no convierte un plato en estrella: con pocas opiniones, la nota se acerca a 3. Se pasa a escala 0–1 con `(promedio − 1) / 4`.
- **Afinidad.** Es lo único personalizado. La calcula el modelo BPR, que entrenamos en Python con 1,1 millones de calificaciones de Food.com. `ModeloBPR` reconoce los ingredientes del plato, los convierte en un vector de 64 números y lo compara con el perfil del cliente, que es el promedio de los platos que calificó (los que no le gustaron restan). Como trae tanta experiencia, la afinidad pesa al menos 0,3 aunque tengamos pocas opiniones propias. Sin historial, vale 0,5 (neutro). Si faltaran los archivos del modelo, se usa un parecido simple (`parecido`): categoría, marcas y precio.
- **Sentimiento.** Ver sección 4.

---

## 4. Cómo "lee" los comentarios (1 min 30 s)

> "El modelo no entiende español de verdad: tiene un vocabulario de palabras con polaridad de −1 a +1. Por ejemplo, 'rico' vale +1 y 'horrible' vale −1."

- **`palabrasDe`** limpia el texto: minúsculas, sin tildes ("Pésimo" = "pesimo").
- **Negaciones.** Si aparece "no", "nunca", "sin"…, las dos palabras siguientes se marcan con `!`. "No estaba rico" invierte el sentido de "rico".
- **Vocabulario inicial** (`VOCABULARIO_BASE`): unas 26 palabras fijas.
- **Aprende palabras nuevas** (`aprenderVocabulario`): si una palabra aparece en **2 o más comentarios**, toma la polaridad de la nota media de esos comentarios. Ejemplo: si "empalagoso" aparece en dos opiniones de 2 estrellas, pasa a valer negativa. Se ignoran palabras de relleno ("con", "que", "muy").

**El tono de cada opinión se mezcla con sus estrellas.** Esto lo corregimos recientemente:

> "Antes, un comentario como 'tenía mucho aceite, pero estaba rica' solo contaba la palabra 'rica' y salía 100 % positivo, aunque llevara 3 estrellas y otra opinión de 1 estrella lo contradijera. Ahora el tono del texto se promedia con las estrellas de esa misma opinión, y un comentario sin palabras conocidas cuenta según sus estrellas."

Ese es un buen ejemplo real para mostrar que el modelo se revisó y mejoró.

---

## 5. Cómo se entrena (1 min 30 s)

> "Entrenar es ajustar los pesos para que el puntaje se parezca a lo que los clientes realmente calificaron."

Pasos de `entrenar()`:

1. **Aprende el vocabulario** nuevo de los comentarios.
2. **Arma los ejemplos.** Cada valoración real es un ejemplo: las señales del plato y la nota real pasada a 0–1 con `(estrellas − 1) / 4`. Al calcular las señales se **excluye esa misma valoración**, porque si no el modelo "haría trampa" viendo la respuesta.
3. **Mínimo 5 ejemplos** (`MINIMO_EJEMPLOS`). Con menos no entrena y lo avisa.
4. **Descenso de gradiente.** 100 vueltas sobre todos los ejemplos, con tasa 0,02. En cada ejemplo calcula el error (predicho − real) y mueve cada peso un poco en la dirección que lo reduce. Los pesos **no pueden ser negativos**.
5. **Mide el error** antes y después (error cuadrático medio). Es lo que muestra Administración: por ejemplo, "0,12 → 0,07".
6. **Se guarda** como JSON en la tabla `modelo_ia` (`aJson` / `desdeJson`). Si el JSON está dañado, vuelve a los valores iniciales.

---

## 6. De puntaje a pantalla (30 s)

En `Recomendador.cpp`, después de filtrar, se calcula el puntaje y se agregan los **motivos** (las etiquetas de cada tarjeta):

| Etiqueta | Condición |
|---|---|
| Parecido a platos que te gustaron | afinidad ≥ 0,65 |
| Muy bien calificado | calidad ≥ 0,7 |
| Buenos comentarios | sentimiento ≥ 0,7 |
| De los más pedidos | popularidad ≥ 0,5 |
| Sale rápido | preparación ≤ 10 min |

Luego se ordena de mayor a menor puntaje y se muestran.

---

## 7. Limitaciones (di esto tú antes de que te pregunten) (45 s)

> "Es un modelo deliberadamente simple, y conocemos sus límites."

- **Pocos datos.** Hoy hay muy pocas valoraciones; sin validación cruzada puede sobreajustarse (está marcado en el código con `shortcut:`).
- **Texto limitado.** Solo entiende palabras de su vocabulario y la negación a 2 palabras de distancia. No entiende frases ni ironía. Palabras como "aceite" o "poco" no dicen nada hasta que aparecen en 2 opiniones.
- **Lineal.** Suma señales; no captura combinaciones complejas.
- **Una nota por cliente y plato.** Si el plato está en varios pedidos, la calificación es la misma.
- **No es de seguridad.** Un error del modelo solo cambia el orden, nunca muestra un plato con un alérgeno del cliente.

---

## 8. Preguntas probables

**¿Por qué no usaron una librería de IA?**
La suma de señales se puede explicar entera y cada peso tiene un significado. La afinidad sí viene de un modelo entrenado aparte (BPR, en Python); C++ solo lee su resultado, y comprobamos que da los mismos puntajes.

**¿Por qué se excluye la propia valoración al entrenar?**
Porque la nota es la respuesta correcta; si el modelo la viera al calcular las señales, aprendería a copiarla en vez de predecirla.

**¿Qué pasa si no hay datos?**
Las señales quedan neutras (0,5) y el modelo usa los pesos iniciales; no se rompe, solo ordena de forma genérica.

**¿Por qué los pesos no pueden ser negativos?**
Para que cada señal siempre "ayude": más calidad nunca puede bajar el puntaje.

**¿Un cliente alérgico podría ver un plato con su alérgeno?**
No. `Recomendador::cumple` lo descarta antes de que el modelo lo puntúe.

**¿Cómo se actualiza?**
El Administrador pulsa "Entrenar modelo". Se recalculan vocabulario y pesos y se guardan en la base de datos.

---

## 9. Cierre (20 s)

> "En resumen: cuatro señales, un puntaje, pesos que se aprenden de las opiniones reales, y filtros de seguridad que el modelo no puede saltarse. Es simple a propósito, y crece a medida que los clientes califican más."
