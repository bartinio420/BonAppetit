# Diagramas de clases y de secuencia

Basados en el PMP (alcance, EDT 2.2 y Sprint Backlog). Siguen la EDT: un diagrama de clases por funcionalidad
(2.2.2 menú y alérgenos, 2.2.3 flujo de recomendación, 2.2.5 cuentas de cliente y perfiles) y los diagramas
de secuencia de las operaciones principales.

Se reutilizan los nombres que ya existen en el código (`Plato`, `Establecimiento`, `Usuario`, `Repositorio<T>`,
`ControladorPlatos`, `ControladorRecomendador`, `Recomendador`, `ServidorApi`, `BaseDatos`). Las clases nuevas son
las que pide el informe y todavía no están en `src/`: alérgenos, aprobación de cocina, filtro de seguridad,
módulo de IA, perfiles de restricción, consentimiento y feedback.

Se ven con cualquier visor de Mermaid (GitHub, VS Code con extensión Mermaid, https://mermaid.live).

## Regla que cruza todos los diagramas

**Tolerancia cero a falsos negativos.** El `FiltroSeguridadAlergenos` (reglas fijas) decide qué platos son seguros
**antes** que la IA. La IA solo ordena y explica, y `ControlSalidaIA` descarta cualquier plato que la IA devuelva
fuera de la lista filtrada. Un plato cuya información de alérgenos no está validada por el Encargado de Cocina
(por ejemplo, con un cambio pendiente de aprobación) se trata como **no seguro**.

---

## 1. Diagramas de clases

### 1.1 Gestión del menú y alérgenos (EDT 2.2.2 · Sprints 1–2)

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

class Plato {
  <<abstract>>
  -int id
  -string nombre
  -string descripcion
  -int precio
  -bool disponible
  -bool activo
  +categoria()* string
  +minutosPreparacion()* int
  +alergenos() List~PlatoAlergeno~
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
  +crear(categoria, datos)$ unique_ptr~Plato~
}
FabricaPlatos ..> Plato : crea

class Ingrediente {
  -int id
  -string nombre
}
class Alergeno {
  -int id
  -string nombre
  -string descripcion
}
class PlatoAlergeno {
  -TipoPresencia tipo
  -bool validado
}
class TipoPresencia {
  <<enumeration>>
  CONTIENE
  TRAZA
}

class SolicitudCambioAlergeno {
  -int id
  -AccionCambio accion
  -TipoPresencia tipo
  -EstadoSolicitud estado
  -string motivo
  -datetime fecha
  +aprobar(EncargadoCocina revisor)
  +rechazar(EncargadoCocina revisor, string motivo)
  +aplicar(Plato plato)
}
class AccionCambio {
  <<enumeration>>
  AGREGAR
  QUITAR
  CAMBIAR_TIPO
}
class EstadoSolicitud {
  <<enumeration>>
  PENDIENTE
  APROBADA
  RECHAZADA
}
class HistorialPlato {
  -int id
  -datetime fecha
  -string accion
  -string datosAnteriores
}

class Usuario {
  <<abstract>>
  -int id
  -string usuario
  -string nombre
  +rol()* string
  +paginaInicio()* string
  +esPersonal()* bool
}
class Personal {
  +puedeAprobarAlergenos() bool
}
class EncargadoCocina {
  +puedeAprobarAlergenos() bool
}
class Cliente
Usuario <|-- Personal
Usuario <|-- Cliente
Personal <|-- EncargadoCocina

Establecimiento "*" -- "*" Plato : ofrece
Plato "*" o-- "*" Ingrediente : se prepara con
Ingrediente "*" --> "*" Alergeno : contiene
Plato "1" *-- "*" PlatoAlergeno : matriz de alérgenos
PlatoAlergeno "*" --> "1" Alergeno
PlatoAlergeno --> TipoPresencia
SolicitudCambioAlergeno "*" --> "1" Plato : modifica
SolicitudCambioAlergeno "*" --> "1" Alergeno
SolicitudCambioAlergeno "*" --> "1" Personal : solicitante
SolicitudCambioAlergeno "*" --> "0..1" EncargadoCocina : revisor
SolicitudCambioAlergeno --> EstadoSolicitud
SolicitudCambioAlergeno --> AccionCambio
Plato "1" *-- "*" HistorialPlato : respaldo histórico
HistorialPlato "*" --> "1" Personal : realizado por

class ControladorPlatos {
  +listar(localId) List~Plato~
  +crear(categoria, datos, Personal) Plato
  +actualizar(id, datos, Personal) Plato
  +darDeBaja(id, Personal)
}
class ControladorAlergenos {
  +matriz() List~PlatoAlergeno~
  +solicitarCambio(platoId, alergenoId, accion, tipo, Personal) SolicitudCambioAlergeno
  +pendientes() List~SolicitudCambioAlergeno~
  +aprobar(solicitudId, Usuario)
  +rechazar(solicitudId, Usuario, motivo)
}
class Repositorio~T~ {
  <<interface>>
  +listar() List~T~
  +buscar(id) T
  +guardar(T entidad)
  +eliminar(id)
}
class RepositorioPlatos
class RepositorioAlergenos
class RepositorioSolicitudes
class RepositorioHistorial
class BaseDatos {
  <<singleton>>
  +instancia()$ BaseDatos
  +ejecutar(sql)
  +transaccion(funcion)
}
Repositorio~T~ <|.. RepositorioPlatos
Repositorio~T~ <|.. RepositorioAlergenos
Repositorio~T~ <|.. RepositorioSolicitudes
Repositorio~T~ <|.. RepositorioHistorial
ControladorPlatos --> RepositorioPlatos
ControladorPlatos --> RepositorioHistorial
ControladorPlatos ..> FabricaPlatos
ControladorAlergenos --> RepositorioAlergenos
ControladorAlergenos --> RepositorioSolicitudes
ControladorAlergenos --> RepositorioPlatos
ControladorAlergenos --> RepositorioHistorial
RepositorioPlatos ..> BaseDatos
RepositorioAlergenos ..> BaseDatos
RepositorioSolicitudes ..> BaseDatos
RepositorioHistorial ..> BaseDatos
```

### 1.2 Flujo de recomendación y módulo de IA (EDT 2.2.3 y 2.2.4 · Sprints 3, 4, 6 y 7)

```mermaid
classDiagram
direction TB

class PerfilRestricciones {
  -List~Alergeno~ alergenos
  -bool vegetariano
  -int presupuesto
  -string categoria
  -int localId
  +esValido() bool
}
class Plato {
  <<abstract>>
  +alergenos() List~PlatoAlergeno~
  +alergenosValidados() bool
}
class Alergeno
PerfilRestricciones "*" --> "*" Alergeno : declara

class ControladorRecomendador {
  +recomendar(PerfilRestricciones) ResultadoRecomendacion
}
class Recomendador {
  +recomendar(List~Plato~ menu, PerfilRestricciones) ResultadoRecomendacion
  -ordenarPorPuntaje(List~Plato~, PerfilRestricciones) List~Recomendacion~
}
class FiltroSeguridadAlergenos {
  +filtrar(List~Plato~ menu, PerfilRestricciones) List~Plato~
  -esSeguro(Plato, PerfilRestricciones) bool
}
class ServicioIA {
  <<interface>>
  +ordenarYExplicar(List~Plato~ seguros, PerfilRestricciones) List~Recomendacion~
}
class ModuloIALLM {
  -int tiempoMaximoMs
  -armarPrompt(List~Plato~, PerfilRestricciones) string
}
class ClienteLLM {
  +completar(string prompt) string
}
class BaseVectorial {
  +embedding(string texto) vector
  +buscarSimilares(vector, int k) List~int~
}
class ControlSalidaIA {
  +validar(List~Recomendacion~ ia, List~Plato~ seguros) List~Recomendacion~
}
class Recomendacion {
  -int puntaje
  -List~string~ motivos
  -string explicacion
}
class ResultadoRecomendacion {
  -List~Recomendacion~ platos
  -string advertencia
  -bool ordenadoPorIA
}
class Feedback {
  -int id
  -bool util
  -string comentario
  -datetime fecha
}
class ControladorFeedback {
  +registrar(recomendacionId, util, comentario)
}
class RepositorioPlatos
class RepositorioFeedback

ControladorRecomendador --> RepositorioPlatos : menú del local
ControladorRecomendador *-- Recomendador
Recomendador *-- FiltroSeguridadAlergenos
Recomendador --> ServicioIA
Recomendador *-- ControlSalidaIA
ServicioIA <|.. ModuloIALLM
ModuloIALLM --> ClienteLLM
ModuloIALLM --> BaseVectorial
FiltroSeguridadAlergenos ..> Plato
FiltroSeguridadAlergenos ..> PerfilRestricciones
Recomendacion "*" --> "1" Plato
ResultadoRecomendacion "1" *-- "*" Recomendacion
Feedback "*" --> "1" Recomendacion
ControladorFeedback --> RepositorioFeedback
ControladorFeedback ..> Feedback
```

`FiltroSeguridadAlergenos.esSeguro()` devuelve `false` si el plato tiene **cualquier** alérgeno declarado por el
cliente, sea `CONTIENE` o `TRAZA`, o si `alergenosValidados()` es falso. No hay parámetros que relajen la regla.

### 1.3 Cuentas de cliente y perfiles (EDT 2.2.5 · Sprints 5 y 8)

```mermaid
classDiagram
direction TB

class Usuario {
  <<abstract>>
  -int id
  -string usuario
  -string nombre
  +rol()* string
  +paginaInicio()* string
}
class Cliente {
  -string email
  -string sal
  -string claveHash
  -datetime ultimoAcceso
}
Usuario <|-- Cliente

class PerfilRestricciones {
  -List~Alergeno~ alergenos
  -bool vegetariano
  -int presupuesto
}
class Consentimiento {
  -string versionAviso
  -datetime fechaAceptacion
  -bool vigente
  +revocar()
}
class Cifrador {
  +cifrar(string texto) bytes
  +descifrar(bytes datos) string
}
class GestorClaves {
  +claveActual() bytes
}
class PoliticaRetencion {
  -int mesesInactividad
  +depurar()
}

class ControladorSesion {
  +iniciar(usuario, clave) string
  +usuarioDe(token) Usuario
  +cerrar(token)
}
class ControladorCuentas {
  +registrar(datos, Consentimiento) Cliente
  +guardarPerfil(Cliente, PerfilRestricciones, Consentimiento)
  +obtenerPerfil(Cliente) PerfilRestricciones
  +eliminarCuenta(Cliente)
}
class RepositorioUsuarios {
  +buscarPorCredenciales(usuario, clave) Usuario
}
class RepositorioPerfiles {
  +guardar(clienteId, PerfilRestricciones)
  +buscar(clienteId) PerfilRestricciones
  +eliminar(clienteId)
}
class RepositorioConsentimientos

Cliente "1" -- "0..1" PerfilRestricciones : guarda
Cliente "1" -- "1..*" Consentimiento : otorga
ControladorCuentas --> RepositorioUsuarios
ControladorCuentas --> RepositorioPerfiles
ControladorCuentas --> RepositorioConsentimientos
ControladorSesion --> RepositorioUsuarios
RepositorioPerfiles --> Cifrador : alergias cifradas
Cifrador --> GestorClaves
PoliticaRetencion --> RepositorioPerfiles
PoliticaRetencion --> RepositorioUsuarios
```

---

## 2. Diagramas de secuencia

### 2.1 Inicio de sesión del personal y roles (EDT 4.4.1)

```mermaid
sequenceDiagram
autonumber
actor U as Personal / Cliente
participant W as login.html
participant API as ServidorApi
participant CS as ControladorSesion
participant RU as RepositorioUsuarios
participant BD as BaseDatos

U->>W: Ingresa usuario y clave
W->>API: POST /api/login
API->>CS: iniciar(usuario, clave)
CS->>RU: buscarPorCredenciales(usuario, clave)
RU->>BD: SELECT ... WHERE clave_hash = SHA2(sal + clave)
BD-->>RU: fila o vacío
alt Credenciales incorrectas
    RU-->>CS: nulo
    CS-->>API: error
    API-->>W: 401 "Usuario o clave incorrectos"
else Credenciales válidas
    RU-->>CS: crearUsuario(rol, ...)
    CS->>CS: genera token de sesión
    CS-->>API: token
    API-->>W: 200 + cookie "sesion" + paginaInicio()
    W-->>U: Redirige a index.html (Personal) o cliente.html (Cliente)
end
```

### 2.2 Modificar los alérgenos de un plato con aprobación de cocina (EDT 4.4.3)

```mermaid
sequenceDiagram
autonumber
actor P as Personal
actor EC as Encargado de Cocina
participant W as Panel de administración
participant API as ServidorApi
participant CA as ControladorAlergenos
participant S as SolicitudCambioAlergeno
participant RS as RepositorioSolicitudes
participant RP as RepositorioPlatos
participant RH as RepositorioHistorial

P->>W: Marca "Contiene maní" en un plato
W->>API: POST /api/platos/{id}/alergenos
API->>API: autorizar() (rol Personal)
API->>CA: solicitarCambio(platoId, alergenoId, AGREGAR, CONTIENE, personal)
CA->>S: new SolicitudCambioAlergeno(PENDIENTE)
CA->>RS: guardar(solicitud)
CA->>RP: marcar plato "en revisión" (validado = false)
Note over RP: Mientras esté en revisión el filtro<br/>lo trata como NO seguro
CA-->>API: solicitud
API-->>W: 202 "Pendiente de aprobación de cocina"

EC->>W: Abre solicitudes pendientes
W->>API: GET /api/solicitudes?estado=PENDIENTE
API->>CA: pendientes()
CA-->>W: lista de solicitudes

EC->>W: Aprueba la solicitud
W->>API: POST /api/solicitudes/{id}/aprobar
API->>CA: aprobar(id, usuario)
alt El usuario no es Encargado de Cocina
    CA-->>API: error de permiso
    API-->>W: 403
else Es Encargado de Cocina
    CA->>S: aprobar(encargado)
    CA->>RH: guardar(respaldo de la matriz anterior)
    CA->>S: aplicar(plato)
    Note over S: Actualiza PlatoAlergeno y marca validado = true
    CA->>RP: guardar(plato) en una transacción
    CA->>RS: guardar(solicitud APROBADA)
    API-->>W: 200 "Cambio aplicado"
end
opt Encargado rechaza
    W->>API: POST /api/solicitudes/{id}/rechazar (motivo)
    API->>CA: rechazar(id, usuario, motivo)
    CA->>RP: restaura validado = true con la matriz anterior
    API-->>W: 200 "Cambio rechazado"
end
```

### 2.3 Cliente obtiene recomendaciones de platos seguros (EDT 3.1, 3.2, 4.3)

```mermaid
sequenceDiagram
autonumber
actor C as Cliente
participant W as Formulario de restricciones
participant API as ServidorApi
participant CR as ControladorRecomendador
participant RP as RepositorioPlatos
participant R as Recomendador
participant F as FiltroSeguridadAlergenos
participant IA as ModuloIALLM
participant BV as BaseVectorial
participant LLM as ClienteLLM
participant CTL as ControlSalidaIA

C->>W: Declara alergias (ej. mariscos, gluten) y local
W->>API: POST /api/recomendar
API->>CR: recomendar(perfil)
CR->>CR: perfil.esValido()
CR->>RP: listarPorLocal(localId) (solo activos y disponibles)
RP-->>CR: menú
CR->>R: recomendar(menú, perfil)
R->>F: filtrar(menú, perfil)
loop Por cada plato del menú
    F->>F: esSeguro(plato, perfil)
    Note right of F: Descarta si tiene un alérgeno declarado<br/>(CONTIENE o TRAZA) o si no está validado
end
F-->>R: platosSeguros
alt No hay platos seguros
    R-->>CR: resultado vacío + advertencia
else Hay platos seguros
    R->>IA: ordenarYExplicar(platosSeguros, perfil)
    IA->>BV: buscarSimilares(embedding(perfil), k)
    BV-->>IA: platos parecidos a las preferencias
    IA->>LLM: completar(prompt con SOLO platosSeguros)
    alt La IA responde a tiempo
        LLM-->>IA: orden + explicaciones
        IA-->>R: recomendacionesIA
        R->>CTL: validar(recomendacionesIA, platosSeguros)
        Note right of CTL: Elimina todo plato que no esté<br/>en platosSeguros
        CTL-->>R: recomendaciones
    else Error o tiempo agotado
        IA-->>R: error
        R->>R: ordenarPorPuntaje(platosSeguros, perfil)
    end
    R-->>CR: ResultadoRecomendacion + advertencia
end
CR-->>API: resultado
API-->>W: 200 JSON
W-->>C: Platos seguros con explicación y mensaje de advertencia visible
```

### 2.4 Cliente guarda su perfil con consentimiento (EDT 2.4.1, 2.4.2, 4.3.4)

```mermaid
sequenceDiagram
autonumber
actor C as Cliente
participant W as Mi perfil
participant API as ServidorApi
participant CC as ControladorCuentas
participant RC as RepositorioConsentimientos
participant RPF as RepositorioPerfiles
participant CF as Cifrador
participant BD as BaseDatos

C->>W: Marca sus alergias y acepta el aviso de privacidad
W->>API: POST /api/perfil
API->>API: autorizar() (sesión de Cliente)
API->>CC: guardarPerfil(cliente, perfil, consentimiento)
alt Sin consentimiento
    CC-->>API: error
    API-->>W: 400 "Debe aceptar el aviso de privacidad"
else Con consentimiento
    CC->>RC: guardar(consentimiento, versionAviso, fecha)
    CC->>RPF: guardar(clienteId, perfil)
    RPF->>CF: cifrar(alergias)
    CF-->>RPF: datos cifrados
    RPF->>BD: INSERT / UPDATE perfiles
    API-->>W: 200 "Perfil guardado"
end
```

### 2.5 Baja de un plato con respaldo histórico (EDT 4.4.4)

```mermaid
sequenceDiagram
autonumber
actor P as Personal
participant W as Panel de administración
participant API as ServidorApi
participant CP as ControladorPlatos
participant RP as RepositorioPlatos
participant RH as RepositorioHistorial
participant PL as Plato

P->>W: Da de baja un plato
W->>API: DELETE /api/platos/{id}
API->>API: autorizar() (rol Personal)
API->>CP: darDeBaja(id, personal)
CP->>RP: buscar(id)
alt No existe
    RP-->>CP: nulo
    CP-->>API: NoEncontrado
    API-->>W: 404
else Existe
    RP-->>CP: plato
    CP->>RH: guardar(HistorialPlato con los datos actuales)
    CP->>PL: darDeBaja() (activo = false)
    CP->>RP: guardar(plato)
    Note over RP: No se borra la fila: deja de aparecer<br/>en el menú y en las recomendaciones
    API-->>W: 200
end
```

### 2.6 Cliente envía feedback sobre una recomendación (EDT 4.3.5, 3.3.3)

```mermaid
sequenceDiagram
autonumber
actor C as Cliente
participant W as Vista de recomendaciones
participant API as ServidorApi
participant CFB as ControladorFeedback
participant RF as RepositorioFeedback

C->>W: Marca "Me sirvió / No me sirvió" y comenta
W->>API: POST /api/feedback
API->>CFB: registrar(recomendacionId, util, comentario)
CFB->>RF: guardar(Feedback)
API-->>W: 201 "Gracias por tu opinión"
Note over RF: El pipeline de feedback usa estos datos<br/>para el ajuste del modelo (Sprint 8)
```
