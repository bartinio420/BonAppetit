# Bon Appetit: MER, clases y vista general del proyecto

Este documento junta lo que hay en el código (`src/`, 6 tablas) con lo que piden el documento de Requisitos (RQF01–27, RQNF01–09) y el PMP (alérgenos, IA, cuentas de cliente).

Para que se pueda leer, el MER y las clases están divididos en **tres módulos**. Cada tabla o clase aparece completa en un solo módulo; en los otros aparece como recuadro mínimo para mostrar la relación.

| Módulo | Tablas |
|---|---|
| **A. Operación del local** | `locales`, `mesas`, `reservas`, `pedidos`, `pedido_items`, `valoraciones`, `alimentos` |
| **B. Menú y alérgenos** | `platos`, `plato_local`, `ingredientes`, `plato_ingrediente`, `alergenos`, `plato_alergeno`, `solicitudes_cambio_alergeno` |
| **C. Cuentas, privacidad y recomendaciones** | `usuarios`, `tokens_recuperacion`, `solicitudes_cambio_dato`, `consentimientos`, `solicitudes_derechos`, `perfiles_restriccion`, `auditoria`, `recomendaciones`, `recomendacion_platos`, `feedback_recomendacion` |

Total: 24 tablas. Hoy existen 6 en `BaseDatos.cpp`: `locales`, `mesas`, `platos`, `pedidos`, `pedido_items` y `usuarios`. Las otras 18 son nuevas.

**Colores en los diagramas de clases y en la vista general:** verde = ya está en el código, amarillo = falta construirlo.

Se ven con cualquier visor de Mermaid (GitHub, VS Code con extensión Mermaid) o abriendo `proyecto_completo.html` en un navegador.

---

## 1. MER (modelo entidad-relación)

### 1.A Operación del local

Pedidos, mesas, reservas, inventario y valoraciones (RQF08–10, 14–19, 21, 23, 24).

```mermaid
erDiagram
    locales {
        int id PK
        string nombre
        string tipo "Restaurante o Food truck"
        string direccion
    }
    mesas {
        int id PK
        int local_id FK
        int numero
        int capacidad
        string ubicacion
        string estado "Libre, Ocupada o Reservada"
        bool activa "false si esta en reparacion"
    }
    reservas {
        int id PK
        int local_id FK
        int mesa_id FK
        int cliente_id FK
        datetime inicio
        datetime fin
        int personas
        string estado "Confirmada, Cancelada o Cumplida"
    }
    pedidos {
        int id PK
        int local_id FK
        int mesa_id FK "nulo = para llevar"
        int cliente_id FK "nulo si no tiene cuenta"
        int garzon_id FK
        string cliente "nombre libre"
        string estado "Pendiente a Pagado o Cancelado"
        datetime creado
    }
    pedido_items {
        int id PK
        int pedido_id FK
        int plato_id FK
        int cantidad
        int precio_unitario "precio del momento"
        string nota
    }
    valoraciones {
        int id PK
        int pedido_item_id FK, UK
        int usuario_id FK
        int nota "1 a 5"
        string comentario
        datetime fecha
    }
    alimentos {
        int id PK
        int local_id FK
        string codigo UK
        string nombre
        date fecha_elaboracion
        date fecha_vencimiento
        int cantidad_inicial
        int cantidad_disponible
        string unidad
    }
    usuarios["usuarios (ver C)"] {
        int id PK
    }
    platos["platos (ver B)"] {
        int id PK
    }

    locales ||--o{ mesas : "tiene"
    locales ||--o{ pedidos : "recibe"
    locales ||--o{ reservas : "recibe"
    locales ||--o{ alimentos : "almacena"
    mesas |o--o{ pedidos : "se sirve en"
    mesas ||--o{ reservas : "se reserva"
    usuarios |o--o{ pedidos : "cliente"
    usuarios |o--o{ pedidos : "garzon que atiende"
    usuarios ||--o{ reservas : "hace"
    usuarios ||--o{ valoraciones : "escribe"
    pedidos ||--|{ pedido_items : "contiene"
    platos ||--o{ pedido_items : "se pide"
    pedido_items ||--o| valoraciones : "se valora"
```

### 1.B Menú y alérgenos

El núcleo de seguridad del proyecto (RQF11–13, 25, 26 y PMP 2.1, 3.1, 4.4).

```mermaid
erDiagram
    platos {
        int id PK
        string nombre
        string descripcion
        string categoria "Entrada, Fondo, Postre o Bebida"
        int precio
        string imagen
        bool vegetariano
        int picante "0 a 3"
        bool activo "baja logica, conserva historial"
    }
    plato_local {
        int plato_id PK, FK
        int local_id PK, FK
        bool disponible "agotado en este local"
    }
    ingredientes {
        int id PK
        string nombre UK
    }
    plato_ingrediente {
        int plato_id PK, FK
        int ingrediente_id PK, FK
    }
    alergenos {
        int id PK
        string nombre UK
        string descripcion
    }
    plato_alergeno {
        int plato_id PK, FK
        int alergeno_id PK, FK
        string tipo "CONTIENE o TRAZA"
        bool validado "solo lo validado es seguro"
        int validado_por FK
        datetime validado_en
    }
    solicitudes_cambio_alergeno {
        int id PK
        int plato_id FK
        int alergeno_id FK
        string accion "AGREGAR, QUITAR o CAMBIAR_TIPO"
        string tipo
        string estado "Pendiente, Aprobada o Rechazada"
        string motivo
        int solicitado_por FK
        int revisado_por FK "Encargado de Cocina"
        datetime fecha
    }
    locales["locales (ver A)"] {
        int id PK
    }
    usuarios["usuarios (ver C)"] {
        int id PK
    }

    locales ||--o{ plato_local : "ofrece"
    platos ||--o{ plato_local : "se ofrece"
    platos ||--o{ plato_ingrediente : "lleva"
    ingredientes ||--o{ plato_ingrediente : "esta en"
    platos ||--o{ plato_alergeno : "matriz"
    alergenos ||--o{ plato_alergeno : "aparece en"
    usuarios |o--o{ plato_alergeno : "valida"
    platos ||--o{ solicitudes_cambio_alergeno : "cambia"
    alergenos ||--o{ solicitudes_cambio_alergeno : "afecta"
    usuarios ||--o{ solicitudes_cambio_alergeno : "solicita"
    usuarios |o--o{ solicitudes_cambio_alergeno : "revisa"
```

### 1.C Cuentas, privacidad y recomendaciones

Usuarios, datos personales (Ley 21.719), auditoría y el historial del recomendador (RQF01–06, 20, 22, 27, RQNF01, 07, 08).

```mermaid
erDiagram
    usuarios {
        int id PK
        string rut_cifrado "AES-256 (RQNF01)"
        string rut_indice "hash para buscar al iniciar sesion"
        string nombres
        string apellidos
        string genero
        string email
        string telefono
        string contacto_emergencia
        string rol "Cliente, Garzon, Cocina, EncargadoCocina, JefeLocal, RRHH, Administrador"
        int local_id FK "solo personal"
        string sal
        string clave_hash
        bool activo
    }
    tokens_recuperacion {
        int id PK
        int usuario_id FK
        string token_hash
        datetime expira
        bool usado
    }
    solicitudes_cambio_dato {
        int id PK
        int usuario_id FK
        string campo "nombres, apellidos, genero o rut"
        string valor_nuevo
        string motivo
        string estado "Pendiente, Aprobada o Rechazada"
        int revisado_por FK "RRHH al personal, Administrador a clientes"
        datetime fecha
    }
    consentimientos {
        int id PK
        int usuario_id FK
        string finalidad "perfil de alergias o historial"
        string version_aviso
        datetime otorgado_en
        datetime revocado_en "nulo si sigue vigente"
    }
    solicitudes_derechos {
        int id PK
        int usuario_id FK
        string tipo "acceso, rectificacion o eliminacion"
        string estado
        datetime creada
        datetime resuelta
    }
    perfiles_restriccion {
        int usuario_id PK, FK
        blob alergias_cifradas "lista de alergenos cifrada"
        bool vegetariano
        int presupuesto
        datetime actualizado
    }
    auditoria {
        int id PK
        int usuario_id FK
        string entidad
        int entidad_id
        string accion
        text valor_anterior
        text valor_nuevo
        datetime fecha
    }
    recomendaciones {
        int id PK
        int local_id FK
        int usuario_id FK "nulo si no guarda historial"
        json preferencias
        bool ordenada_por_ia
        datetime fecha
    }
    recomendacion_platos {
        int recomendacion_id PK, FK
        int plato_id PK, FK
        int posicion
        int puntaje
        text explicacion
        int pedido_item_id FK "si termino pidiendolo"
    }
    feedback_recomendacion {
        int id PK
        int recomendacion_id FK
        bool util
        string comentario
        datetime fecha
    }
    locales["locales (ver A)"] {
        int id PK
    }
    platos["platos (ver B)"] {
        int id PK
    }
    pedido_items["pedido_items (ver A)"] {
        int id PK
    }

    locales |o--o{ usuarios : "emplea"
    usuarios ||--o{ tokens_recuperacion : "recupera clave"
    usuarios ||--o{ solicitudes_cambio_dato : "solicita"
    usuarios |o--o{ solicitudes_cambio_dato : "revisa"
    usuarios ||--o{ consentimientos : "otorga"
    usuarios ||--o{ solicitudes_derechos : "pide"
    usuarios ||--o| perfiles_restriccion : "tiene"
    usuarios ||--o{ auditoria : "realiza"
    usuarios |o--o{ recomendaciones : "recibe"
    locales ||--o{ recomendaciones : "origen"
    recomendaciones ||--|{ recomendacion_platos : "sugiere"
    platos ||--o{ recomendacion_platos : "es sugerido"
    pedido_items |o--o| recomendacion_platos : "cumple"
    recomendaciones ||--o{ feedback_recomendacion : "se califica"
```

### Decisiones de diseño que conviene confirmar

1. **Alergias de clientes** (`perfiles_restriccion.alergias_cifradas`): van cifradas en un solo campo, por eso no tienen llave foránea a `alergenos`. Si se cifrara la columna del alérgeno, no se podría hacer `JOIN` (RQNF01 y PMP 2.4.1).
2. **El RUT va cifrado** (AES-256, RQNF01). Por eso `rut_indice` guarda un hash para poder buscarlo en el login (RQF01).
3. **Un solo origen de verdad para la seguridad:** la matriz `plato_alergeno`, la que valida cocina. No hay una tabla `ingrediente_alergeno`, que sí estaba en `docs/diagramas.md`: tener los alérgenos en dos lugares puede dar respuestas distintas.
4. **`auditoria` reemplaza varias tablas de historial:** el historial de modificaciones de datos (RQF06), el respaldo histórico de platos y el registro de quién hizo qué (RQNF08).
5. **`plato_local.disponible`** permite que el Jefe de local agote un plato solo en su local (RQF13). `platos.activo` es la baja general sin perder el historial de ventas.
6. **Los reportes** (RQF10, 21, 24) son consultas sobre estas tablas, no tablas propias.
7. **Las sesiones** siguen en memoria (ver `ControladorSesion`). Si se necesita que sobrevivan a un reinicio, falta una tabla `sesiones`.

### Lo que cambia respecto a lo que ya hay en el código

| Tabla actual | Cambio |
|---|---|
| `usuarios` | `usuario` pasa a ser `rut_cifrado` + `rut_indice`. Se agregan nombres, apellidos, correo, teléfono, contacto de emergencia, género, `local_id` y `activo`. `rol` pasa de 2 valores (Cliente / Personal) a 7. |
| `platos` | Se agrega `imagen` y `activo`. `sin_gluten` queda redundante porque lo reemplaza la matriz de alérgenos. `disponible` pasa a `plato_local`. |
| `mesas` | Se agregan `ubicacion` y `activa`. |
| `pedidos` | Se agregan `cliente_id` y `garzon_id`. La columna `cliente` (texto libre) se queda para quien no tiene cuenta. |
| `locales`, `pedido_items` | Sin cambios. |

---

## 2. Diseño de clases

### 2.1 Personas y cuentas

Las clases `Usuario`, `Cliente` y `Personal` ya existen. Los siete roles de los Requisitos se modelan como subclases de `Personal`, igual que hoy se hace con `Cliente` y `Personal` (herencia + polimorfismo en `rol()` y `paginaInicio()`).

```mermaid
classDiagram
direction TB

class Usuario {
  <<abstract>>
  -int id
  -string rutCifrado
  -string nombres
  -string apellidos
  -string email
  +rol()* string
  +paginaInicio()* string
  +esPersonal()* bool
}
class Cliente
class Personal
class Garzon
class Cocina
class EncargadoCocina
class JefeLocal
class RecursosHumanos
class Administrador
Usuario <|-- Cliente
Usuario <|-- Personal
Personal <|-- Garzon
Personal <|-- Cocina
Cocina <|-- EncargadoCocina
Personal <|-- JefeLocal
Personal <|-- RecursosHumanos
Personal <|-- Administrador

class PerfilRestriccion {
  -List~Alergeno~ alergenos
  -bool vegetariano
  -int presupuesto
  +esValido() bool
}
class Alergeno
class Consentimiento {
  -string finalidad
  -datetime otorgadoEn
  -datetime revocadoEn
  +revocar()
}
class SolicitudDerecho {
  -string tipo
  -EstadoSolicitud estado
}
class SolicitudCambioDato {
  -string campo
  -string valorNuevo
  -EstadoSolicitud estado
  +aprobar(Usuario)
  +rechazar(Usuario)
}

Cliente "1" -- "0..1" PerfilRestriccion : guarda
Cliente "1" -- "*" Consentimiento : otorga
Cliente "1" -- "*" SolicitudDerecho : pide
Usuario "1" -- "*" SolicitudCambioDato : solicita
PerfilRestriccion "*" --> "*" Alergeno : declara

classDef existe fill:#d4edda,stroke:#2d6a3e,color:#000
classDef nuevo fill:#fff3cd,stroke:#b58900,color:#000
cssClass "Usuario,Cliente,Personal" existe
cssClass "Garzon,Cocina,EncargadoCocina,JefeLocal,RecursosHumanos,Administrador,PerfilRestriccion,Alergeno,Consentimiento,SolicitudDerecho,SolicitudCambioDato" nuevo
```

### 2.2 Menú y alérgenos

`Plato` y sus cuatro subclases, `FabricaPlatos` y `Establecimiento` ya existen. La matriz de alérgenos y sus aprobaciones son nuevas.

```mermaid
classDiagram
direction TB

class Plato {
  <<abstract>>
  -int id
  -string nombre
  -string descripcion
  -int precio
  -string imagen
  -bool activo
  +categoria()* string
  +minutosPreparacion()* int
  +alergenosValidados() bool
  +darDeBaja()
}
class Entrada
class Fondo
class Postre
class Bebida
Plato <|-- Entrada
Plato <|-- Fondo
Plato <|-- Postre
Plato <|-- Bebida

class FabricaPlatos {
  +crear(categoria, datos)$ Plato
}
FabricaPlatos ..> Plato : crea

class Establecimiento {
  <<abstract>>
  +tipo()* string
  +usaMesas()* bool
}
class Ingrediente {
  -string nombre
}
class Alergeno {
  -string nombre
  -string descripcion
}
class PlatoAlergeno {
  -TipoPresencia tipo
  -bool validado
  -datetime validadoEn
}
class SolicitudCambioAlergeno {
  -AccionCambio accion
  -TipoPresencia tipo
  -EstadoSolicitud estado
  -string motivo
  +aprobar(EncargadoCocina)
  +rechazar(EncargadoCocina)
  +aplicar(Plato)
}
class Personal
class EncargadoCocina
Personal <|-- EncargadoCocina

class TipoPresencia {
  <<enumeration>>
  CONTIENE
  TRAZA
}
class AccionCambio {
  <<enumeration>>
  AGREGAR
  QUITAR
  CAMBIAR_TIPO
}
class EstadoSolicitud {
  <<enumeration>>
  Pendiente
  Aprobada
  Rechazada
}

Establecimiento "*" -- "*" Plato : ofrece
Plato "*" o-- "*" Ingrediente : lleva
Plato "1" *-- "*" PlatoAlergeno : matriz
PlatoAlergeno "*" --> "1" Alergeno
PlatoAlergeno --> TipoPresencia
SolicitudCambioAlergeno "*" --> "1" Plato : modifica
SolicitudCambioAlergeno "*" --> "1" Alergeno
SolicitudCambioAlergeno "*" --> "1" Personal : solicita
SolicitudCambioAlergeno "*" --> "0..1" EncargadoCocina : revisa
SolicitudCambioAlergeno --> EstadoSolicitud
SolicitudCambioAlergeno --> AccionCambio

classDef existe fill:#d4edda,stroke:#2d6a3e,color:#000
classDef nuevo fill:#fff3cd,stroke:#b58900,color:#000
cssClass "Plato,Entrada,Fondo,Postre,Bebida,FabricaPlatos,Establecimiento,Personal" existe
cssClass "Ingrediente,Alergeno,PlatoAlergeno,SolicitudCambioAlergeno,EncargadoCocina,TipoPresencia,AccionCambio,EstadoSolicitud" nuevo
```

### 2.3 Operación del local

Pedidos, mesas, reservas, inventario y valoraciones. `Pedido`, `ItemPedido`, `Mesa` y los locales ya están hechos; reservas, inventario y valoraciones son nuevos.

```mermaid
classDiagram
direction TB

class Establecimiento {
  <<abstract>>
  -int id
  -string nombre
  -string direccion
  +tipo()* string
  +usaMesas()* bool
}
class Restaurante
class FoodTruck
Establecimiento <|-- Restaurante
Establecimiento <|-- FoodTruck

class Mesa {
  -int numero
  -int capacidad
  -string ubicacion
  -EstadoMesa estado
  -bool activa
  +ocupar()
  +reservar()
  +liberar()
  +deshabilitar()
}
class Reserva {
  -datetime inicio
  -datetime fin
  -int personas
  -EstadoReserva estado
  +cancelar()
}
class Pedido {
  -EstadoPedido estado
  -datetime creado
  +agregarItem(Plato, int)
  +total() int
  +avanzar()
  +cancelar()
  +estaActivo() bool
}
class ItemPedido {
  -int cantidad
  -int precioUnitario
  -string nota
  +subtotal() int
}
class Valoracion {
  -int nota
  -string comentario
}
class Alimento {
  -string codigo
  -string nombre
  -date fechaVencimiento
  -int cantidadInicial
  -int cantidadDisponible
  +actualizarCantidad(int)
  +porcentajeUso() int
}
class Plato
class Cliente
class Garzon

class EstadoPedido {
  <<enumeration>>
  Pendiente
  EnPreparacion
  Listo
  Entregado
  Pagado
  Cancelado
}
class EstadoMesa {
  <<enumeration>>
  Libre
  Ocupada
  Reservada
}
class EstadoReserva {
  <<enumeration>>
  Confirmada
  Cancelada
  Cumplida
}

Establecimiento "1" -- "*" Mesa : tiene
Establecimiento "1" -- "*" Pedido : recibe
Establecimiento "1" -- "*" Alimento : almacena
Mesa "1" -- "*" Reserva
Mesa "0..1" -- "*" Pedido : se sirve en
Cliente "1" -- "*" Reserva : hace
Cliente "0..1" -- "*" Pedido : cliente
Garzon "1" -- "*" Pedido : atiende
Pedido "1" *-- "1..*" ItemPedido : composicion
ItemPedido "*" --> "1" Plato
ItemPedido "1" -- "0..1" Valoracion
Cliente "1" -- "*" Valoracion : escribe
Pedido --> EstadoPedido
Mesa --> EstadoMesa
Reserva --> EstadoReserva

classDef existe fill:#d4edda,stroke:#2d6a3e,color:#000
classDef nuevo fill:#fff3cd,stroke:#b58900,color:#000
cssClass "Establecimiento,Restaurante,FoodTruck,Mesa,Pedido,ItemPedido,Plato,Cliente,EstadoPedido,EstadoMesa" existe
cssClass "Reserva,Valoracion,Alimento,Garzon,EstadoReserva" nuevo
```

### 2.4 Servicios: recomendación segura, IA, cifrado, auditoría y reportes

```mermaid
classDiagram
direction TB

class ControladorRecomendador {
  +recomendar(PerfilRestriccion) ResultadoRecomendacion
  +registrarFeedback(id, util, comentario)
}
class Recomendador {
  +recomendar(menu, PerfilRestriccion) List~Recomendacion~
}
class FiltroSeguridadAlergenos {
  +filtrar(menu, PerfilRestriccion) List~Plato~
  -esSeguro(Plato, PerfilRestriccion) bool
}
class ServicioIA {
  <<interface>>
  +ordenarYExplicar(seguros, PerfilRestriccion) List~Recomendacion~
}
class ModuloIALLM {
  -int tiempoMaximoMs
  -armarPrompt() string
}
class ClienteLLM {
  +completar(prompt) string
}
class BaseVectorial {
  +embedding(texto) vector
  +buscarSimilares(vector, k) List~int~
}
class ControlSalidaIA {
  +validar(ia, seguros) List~Recomendacion~
}
class ResultadoRecomendacion {
  -List~Recomendacion~ platos
  -string advertencia
  -bool ordenadoPorIA
}
class RegistroRecomendacion {
  -json preferencias
  -bool ordenadaPorIA
  -datetime fecha
}
class Recomendacion {
  -int puntaje
  -string explicacion
}
class FeedbackRecomendacion {
  -bool util
  -string comentario
}

class Cifrador {
  +cifrar(texto) bytes
  +descifrar(bytes) string
}
class GestorClaves {
  +claveActual() bytes
}
class Auditor {
  +registrar(usuario, entidad, accion, antes, despues)
}
class PoliticaRetencion {
  -int mesesInactividad
  +depurar()
}
class ServicioCorreo {
  +enviarCodigo(email, codigo)
  +enviarAviso(email, texto)
}
class GeneradorReporte {
  <<interface>>
  +generar(filtros) Reporte
}
class ReporteVentas
class ReporteValoraciones
class ReporteAlimentos
class ExportadorPDF {
  +exportar(Reporte) bytes
}

ControladorRecomendador *-- Recomendador
Recomendador *-- FiltroSeguridadAlergenos
Recomendador --> ServicioIA
Recomendador *-- ControlSalidaIA
ServicioIA <|.. ModuloIALLM
ModuloIALLM --> ClienteLLM
ModuloIALLM --> BaseVectorial
Recomendador ..> ResultadoRecomendacion
RegistroRecomendacion "1" *-- "*" Recomendacion
RegistroRecomendacion "1" -- "*" FeedbackRecomendacion
ResultadoRecomendacion ..> RegistroRecomendacion : se guarda como

Cifrador --> GestorClaves
GeneradorReporte <|.. ReporteVentas
GeneradorReporte <|.. ReporteValoraciones
GeneradorReporte <|.. ReporteAlimentos
ExportadorPDF ..> GeneradorReporte

classDef existe fill:#d4edda,stroke:#2d6a3e,color:#000
classDef nuevo fill:#fff3cd,stroke:#b58900,color:#000
cssClass "ControladorRecomendador,Recomendador,Recomendacion" existe
cssClass "FiltroSeguridadAlergenos,ServicioIA,ModuloIALLM,ClienteLLM,BaseVectorial,ControlSalidaIA,ResultadoRecomendacion,RegistroRecomendacion,FeedbackRecomendacion,Cifrador,GestorClaves,Auditor,PoliticaRetencion,ServicioCorreo,GeneradorReporte,ReporteVentas,ReporteValoraciones,ReporteAlimentos,ExportadorPDF" nuevo
```

**Regla que cruza todo (PMP):** tolerancia cero a falsos negativos. `FiltroSeguridadAlergenos.esSeguro()` devuelve `false` si el plato tiene **cualquier** alérgeno declarado por el cliente (sea `CONTIENE` o `TRAZA`) o si su información no está validada. La IA solo ordena y explica lo que el filtro dejó pasar, y `ControlSalidaIA` descarta cualquier plato que la IA agregue fuera de esa lista. Si la IA falla o se demora, se muestra la lista filtrada sin ordenar.

**Hoy el `Recomendador` no cumple esa regla:** filtra solo por `vegetariano`, `sinGluten`, picante y presupuesto, sin matriz de alérgenos.

### 2.5 Controladores y repositorios

Cada controlador recibe los repositorios por el constructor (como hace `main.cpp`). Cada repositorio implementa `Repositorio<T>` y es el único que toca `BaseDatos`.

| Controlador | Estado | Repositorios que usa | Requisitos que atiende |
|---|---|---|---|
| `ControladorSesion` | hecho | Usuarios | RQF01, 03 |
| `ControladorLocales` | hecho | Locales, Mesas, Platos, Pedidos | resumen de Inicio |
| `ControladorPlatos` | hecho (agregar Auditoría) | Platos, Auditoría | RQF11, 12, 13 |
| `ControladorMesas` | hecho | Mesas, Pedidos | RQF17, 19 |
| `ControladorPedidos` | hecho | Locales, Mesas, Platos, Pedidos | RQF14, 15, 16 |
| `ControladorRecomendador` | hecho (agregar Perfiles y Recomendaciones) | Platos, Pedidos, Perfiles, Recomendaciones | RQF20, 27 |
| `ControladorUsuarios` | nuevo | Usuarios, Perfiles, Solicitudes, Auditoría | RQF02, 04, 05, 06 |
| `ControladorPrivacidad` | nuevo | Consentimientos, Solicitudes, Perfiles, Recomendaciones | RQF22 |
| `ControladorAlergenos` | nuevo | Alergenos, SolicitudesAlergeno, Platos, Auditoría | RQF25, 26 |
| `ControladorReservas` | nuevo | Reservas, Mesas | RQF18 |
| `ControladorAlimentos` | nuevo | Alimentos, Auditoría | RQF08, 09 y la historia sin código |
| `ControladorValoraciones` | nuevo | Valoraciones, Pedidos | RQF23 |
| `ControladorReportes` | nuevo | Pedidos, Valoraciones, Alimentos | RQF10, 21, 24, RQNF09 |

| Repositorio | Estado | Tablas |
|---|---|---|
| `RepositorioLocales` | hecho | `locales` |
| `RepositorioMesas` | hecho | `mesas` |
| `RepositorioPlatos` | hecho | `platos`, `plato_local`, `ingredientes`, `plato_ingrediente` |
| `RepositorioPedidos` | hecho | `pedidos`, `pedido_items` |
| `RepositorioUsuarios` | hecho | `usuarios`, `tokens_recuperacion` |
| `RepositorioAlergenos` | nuevo | `alergenos`, `plato_alergeno` |
| `RepositorioSolicitudesAlergeno` | nuevo | `solicitudes_cambio_alergeno` |
| `RepositorioReservas` | nuevo | `reservas` |
| `RepositorioAlimentos` | nuevo | `alimentos` |
| `RepositorioValoraciones` | nuevo | `valoraciones` |
| `RepositorioPerfiles` | nuevo | `perfiles_restriccion` |
| `RepositorioConsentimientos` | nuevo | `consentimientos` |
| `RepositorioSolicitudes` | nuevo | `solicitudes_cambio_dato`, `solicitudes_derechos` |
| `RepositorioRecomendaciones` | nuevo | `recomendaciones`, `recomendacion_platos`, `feedback_recomendacion` |
| `RepositorioAuditoria` | nuevo | `auditoria` |

Los 15 repositorios cubren las 24 tablas. `ServidorApi` recibe todos los controladores por el constructor.

---

## 3. Vista general del proyecto

Cómo se conecta todo, de arriba hacia abajo: quién entra, por dónde, qué capa lo atiende y dónde queda guardado.

```mermaid
flowchart TB
    per(["<b>Personas</b><br/>Cliente · Garzón · Cocina y Encargado de Cocina<br/>Jefe de local · RRHH · Administrador"])

    w1["<b>Interfaz web: hecha</b> (carpeta web/)<br/>login.html, cliente.html (menú),<br/>index.html (Inicio, Pedidos, Mesas, Menú, Recomendador)"]:::hecho
    w2["<b>Interfaz web: falta</b><br/>registro y recuperar clave, mi perfil y alergias,<br/>reservas, inventario, panel de alérgenos y aprobaciones,<br/>reportes, valoraciones e historial"]:::falta

    api["<b>ServidorApi</b> (cpp-httplib): rutas /api/... en JSON y autorizar() por rol<br/>Falta: HTTPS (TLS 1.3) y doble factor del Administrador"]:::hecho

    subgraph app["Aplicación en C++ (src/)"]
        ctrl["<b>Controladores</b><br/>6 hechos, 7 nuevos"]:::mixto
        serv["<b>Servicios</b><br/>Recomendador hecho, sin filtro de alérgenos<br/>Faltan: Filtro, Control de IA, Cifrador,<br/>Auditor, Reportes PDF"]:::mixto
        repo["<b>Repositorios</b><br/>5 hechos, 10 nuevos<br/>sobre BaseDatos (Singleton)"]:::mixto
        dom["<b>Modelo de dominio</b><br/>Hechos: Establecimiento, Mesa, Plato, Pedido, Usuario<br/>Faltan: Reserva, Alérgenos, Alimento, Valoración,<br/>Perfil, Consentimiento y los roles"]:::mixto
    end

    mysql[("<b>MySQL bonappetit</b><br/>6 tablas hechas, 18 por crear")]:::mixto
    llm["API del modelo<br/>de lenguaje"]:::falta
    vec["Base de datos<br/>vectorial"]:::falta
    mail["Servidor de correo:<br/>códigos y avisos"]:::falta
    amb["<b>Ambientes</b><br/>Desarrollo local: hecho<br/>Staging y producción con dominio y SSL: faltan"]:::falta

    per --> w1
    per --> w2
    w1 -->|"HTTP + JSON"| api
    w2 -->|"HTTP + JSON"| api
    api --> ctrl
    ctrl --> serv
    ctrl --> repo
    serv --> dom
    ctrl --> dom
    repo --> mysql
    serv --> llm
    serv --> vec
    ctrl --> mail
    app -.->|"se despliega en"| amb

    classDef hecho fill:#d4edda,stroke:#2d6a3e,color:#000
    classDef falta fill:#fff3cd,stroke:#b58900,color:#000
    classDef mixto fill:#e2f0d9,stroke:#b58900,stroke-width:3px,stroke-dasharray:5 3,color:#000
```

Borde punteado = parte hecha y parte por construir. El detalle de cada capa está en las secciones 1 y 2.
