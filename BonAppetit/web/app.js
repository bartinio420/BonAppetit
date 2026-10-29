// Interfaz de Bon Appetit.
// Este archivo solo dibuja pantallas y llama a la API: las reglas del negocio
// (estados de pedidos, mesas, recomendador) estan en las clases de C++.

const $ = (selector) => document.querySelector(selector);

const estado = {
  locales: [],
  local: null,       // local seleccionado
  platos: [],
  vista: "inicio",
  filtroMenu: "Todos",
  carrito: {},       // platoId -> cantidad (ventana de nuevo pedido)
  platoEditando: null,
};

const TITULOS = {
  inicio: ["Inicio", "Resumen del local"],
  pedidos: ["Pedidos", "Registro y seguimiento"],
  mesas: ["Mesas", "Estado de las mesas del local"],
  menu: ["Menú", "Platos de la cadena"],
  recomendador: ["Recomendador", "Sugerencias según lo que pide el cliente"],
};

const ESTADOS_ACTIVOS = ["Pendiente", "En preparacion", "Listo", "Entregado"];
const NOMBRE_ESTADO = { "En preparacion": "En preparación" };
const SIGUIENTE = {
  "Pendiente": "A cocina",
  "En preparacion": "Marcar listo",
  "Listo": "Entregar",
  "Entregado": "Cobrar",
};
const PICANTE = ["", "Picante suave", "Picante medio", "Muy picante"];

// ------------------------------------------------------------ utilidades

const pesos = (n) => "$" + Number(n).toLocaleString("es-CL");
const hora = (fecha) => (fecha || "").slice(11, 16);
const nombreEstado = (e) => NOMBRE_ESTADO[e] || e;

function esc(texto) {
  return String(texto).replace(/[&<>"']/g, (c) =>
    ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
}

async function api(ruta, metodo = "GET", datos) {
  const opciones = { method: metodo };
  if (datos !== undefined) {
    opciones.headers = { "Content-Type": "application/json" };
    opciones.body = JSON.stringify(datos);
  }
  let respuesta;
  try {
    respuesta = await fetch("/api" + ruta, opciones);
  } catch (e) {
    throw new Error("No hay conexión con el servidor. ¿Sigue abierto BonAppetit?");
  }
  if (respuesta.status === 401) location.href = "/login.html";  // la sesion se cerro o expiro
  const cuerpo = await respuesta.json().catch(() => ({}));
  if (!respuesta.ok) throw new Error(cuerpo.error || "Ocurrió un error");
  return cuerpo;
}

let temporizadorAviso;
function avisar(mensaje) {
  const caja = $("#aviso");
  caja.textContent = mensaje;
  caja.hidden = false;
  clearTimeout(temporizadorAviso);
  temporizadorAviso = setTimeout(() => (caja.hidden = true), 4000);
}

// Ejecuta una accion contra la API y muestra el error si falla.
async function intentar(accion) {
  try {
    await accion();
  } catch (e) {
    avisar(e.message);
  }
}

function dondeVa(pedido) {
  return pedido.mesaId ? "Mesa " + pedido.mesaNumero : "Para llevar";
}

function etiquetasPlato(p) {
  const lista = [];
  if (p.vegetariano) lista.push("Vegetariano");
  if (p.sinGluten) lista.push("Sin gluten");
  if (p.picante > 0) lista.push(PICANTE[p.picante]);
  return lista;
}

// ------------------------------------------------------------ navegacion

function mostrarVista(nombre) {
  if (!TITULOS[nombre]) nombre = "inicio";
  estado.vista = nombre;
  document.querySelectorAll(".vista").forEach((v) => (v.hidden = v.id !== "vista-" + nombre));
  document.querySelectorAll("#menu-lateral a").forEach((a) =>
    a.classList.toggle("activo", a.dataset.vista === nombre));
  $("#titulo-vista").textContent = TITULOS[nombre][0];
  $("#subtitulo-vista").textContent = TITULOS[nombre][1];
  recargar();
}

function recargar() {
  const cargadores = {
    inicio: cargarInicio,
    pedidos: cargarPedidos,
    mesas: cargarMesas,
    menu: cargarMenu,
    recomendador: () => {},
  };
  intentar(cargadores[estado.vista]);
}

// ---------------------------------------------------------------- inicio

async function cargarInicio() {
  const [resumen, pedidos] = await Promise.all([
    api("/resumen?local=" + estado.local.id),
    api("/pedidos?local=" + estado.local.id),
  ]);

  const mesas = estado.local.usaMesas
    ? `${resumen.mesasOcupadas} de ${resumen.mesasTotal}`
    : "No aplica";
  $("#numeros").innerHTML = `
    <div class="numero"><span>Pedidos en curso</span><strong>${resumen.pedidosActivos}</strong></div>
    <div class="numero"><span>Mesas ocupadas</span><strong>${mesas}</strong></div>
    <div class="numero"><span>Ventas de hoy</span><strong>${pesos(resumen.ventasHoy)}</strong></div>
    <div class="numero"><span>Platos disponibles</span><strong>${resumen.platosDisponibles}</strong></div>`;

  const activos = pedidos.filter((p) => p.activo);
  $("#inicio-pedidos").innerHTML = activos.length
    ? activos.map((p) => `
        <div class="renglon">
          <span><strong>#${p.id}</strong> · ${dondeVa(p)}${p.cliente ? " · " + esc(p.cliente) : ""}</span>
          <span><span class="etiqueta">${nombreEstado(p.estado)}</span> &nbsp;${pesos(p.total)}</span>
        </div>`).join("")
    : `<p class="vacio">No hay pedidos en curso.</p>`;

  $("#inicio-top").innerHTML = resumen.masPedidos.length
    ? resumen.masPedidos.map((m) => `
        <div class="renglon"><span>${esc(m.nombre)}</span><strong>${m.veces}</strong></div>`).join("")
    : `<p class="vacio">Todavía no hay pedidos en este local.</p>`;
}

// --------------------------------------------------------------- pedidos

function tarjetaPedido(p) {
  const items = p.items.map((i) => `<li>${i.cantidad} × ${esc(i.nombre)}</li>`).join("");
  const puedeCancelar = p.estado === "Pendiente" || p.estado === "En preparacion";
  return `
    <article class="pedido">
      <header><strong>#${p.id} · ${dondeVa(p)}</strong><span class="suave">${hora(p.creado)}</span></header>
      ${p.cliente ? `<p class="suave">${esc(p.cliente)}</p>` : ""}
      <ul>${items}</ul>
      <div class="pie">
        <strong>${pesos(p.total)}</strong>
        <span>
          ${puedeCancelar ? `<button class="boton texto chico" data-cancelar="${p.id}">Cancelar</button>` : ""}
          <button class="boton primario chico" data-avanzar="${p.id}">${SIGUIENTE[p.estado]}</button>
        </span>
      </div>
    </article>`;
}

async function cargarPedidos() {
  const pedidos = await api("/pedidos?local=" + estado.local.id);

  $("#tablero").innerHTML = ESTADOS_ACTIVOS.map((nombre) => {
    const delEstado = pedidos.filter((p) => p.estado === nombre).reverse();  // el mas antiguo arriba
    return `
      <div class="columna">
        <h3>${nombreEstado(nombre)} <span>${delEstado.length}</span></h3>
        ${delEstado.map(tarjetaPedido).join("")}
      </div>`;
  }).join("");

  const cerrados = pedidos.filter((p) => !p.activo).slice(0, 10);
  $("#pedidos-cerrados").innerHTML = cerrados.length
    ? cerrados.map((p) => `
        <div class="renglon">
          <span><strong>#${p.id}</strong> · ${dondeVa(p)} · ${p.items.map((i) => i.cantidad + " × " + esc(i.nombre)).join(", ")}</span>
          <span><span class="etiqueta ${p.estado === "Pagado" ? "oscura" : "gris"}">${p.estado}</span> &nbsp;${pesos(p.total)}</span>
        </div>`).join("")
    : `<p class="vacio">Aún no hay pedidos pagados ni cancelados.</p>`;
}

$("#tablero").addEventListener("click", (evento) => {
  const boton = evento.target.closest("button");
  if (!boton) return;
  if (boton.dataset.avanzar) {
    intentar(async () => {
      await api(`/pedidos/${boton.dataset.avanzar}/avanzar`, "PUT");
      await cargarPedidos();
    });
  } else if (boton.dataset.cancelar && confirm("¿Cancelar el pedido #" + boton.dataset.cancelar + "?")) {
    intentar(async () => {
      await api(`/pedidos/${boton.dataset.cancelar}/cancelar`, "PUT");
      await cargarPedidos();
    });
  }
});

// ----- ventana de nuevo pedido

function dibujarCarrito() {
  const disponibles = estado.platos.filter((p) => p.disponible);
  let html = "";
  for (const categoria of ["Entrada", "Fondo", "Postre", "Bebida"]) {
    const grupo = disponibles.filter((p) => p.categoria === categoria);
    if (!grupo.length) continue;
    html += `<h4>${categoria}s</h4>`;
    html += grupo.map((p) => `
      <div class="linea-plato">
        <span>${esc(p.nombre)}<br><small>${pesos(p.precio)}</small></span>
        <span class="cantidad">
          <button type="button" data-menos="${p.id}" aria-label="Quitar uno">−</button>
          <b>${estado.carrito[p.id] || 0}</b>
          <button type="button" data-mas="${p.id}" aria-label="Agregar uno">+</button>
        </span>
      </div>`).join("");
  }
  const lista = $("#pedido-platos");
  const posicion = lista.scrollTop;
  lista.innerHTML = html;
  lista.scrollTop = posicion;

  const total = disponibles.reduce((suma, p) => suma + (estado.carrito[p.id] || 0) * p.precio, 0);
  $("#pedido-total").textContent = pesos(total);
}

$("#btn-nuevo-pedido").addEventListener("click", () => intentar(async () => {
  estado.platos = await api("/platos");
  estado.carrito = {};
  $("#form-pedido").reset();

  $("#campo-mesa").hidden = !estado.local.usaMesas;
  if (estado.local.usaMesas) {
    const mesas = await api("/mesas?local=" + estado.local.id);
    const libres = mesas.filter((m) => m.estado !== "Ocupada");
    $("#form-pedido").mesaId.innerHTML =
      `<option value="0">Para llevar</option>` +
      libres.map((m) => `<option value="${m.id}">Mesa ${m.numero} (${m.capacidad} personas)${m.estado === "Reservada" ? " · reservada" : ""}</option>`).join("");
  }
  dibujarCarrito();
  $("#dlg-pedido").showModal();
}));

$("#pedido-platos").addEventListener("click", (evento) => {
  const boton = evento.target.closest("button");
  if (!boton) return;
  const id = boton.dataset.mas || boton.dataset.menos;
  const actual = estado.carrito[id] || 0;
  estado.carrito[id] = Math.max(0, actual + (boton.dataset.mas ? 1 : -1));
  dibujarCarrito();
});

$("#form-pedido").addEventListener("submit", (evento) => {
  evento.preventDefault();
  const formulario = evento.target;
  const items = Object.entries(estado.carrito)
    .filter(([, cantidad]) => cantidad > 0)
    .map(([platoId, cantidad]) => ({ platoId: Number(platoId), cantidad }));
  if (!items.length) return avisar("Agrega al menos un plato al pedido.");

  intentar(async () => {
    const pedido = await api("/pedidos", "POST", {
      localId: estado.local.id,
      mesaId: estado.local.usaMesas ? Number(formulario.mesaId.value) : 0,
      cliente: formulario.cliente.value.trim(),
      items,
    });
    $("#dlg-pedido").close();
    avisar(`Pedido #${pedido.id} creado (${dondeVa(pedido)}).`);
    await cargarPedidos();
  });
});

// ----------------------------------------------------------------- mesas

async function cargarMesas() {
  if (!estado.local.usaMesas) {
    $("#mesas").innerHTML = `<p class="vacio">Este local es un food truck: no tiene mesas, todos los pedidos son para llevar.</p>`;
    return;
  }
  const mesas = await api("/mesas?local=" + estado.local.id);
  $("#mesas").innerHTML = mesas.map((m) => {
    let boton = "";
    if (m.estado === "Libre") boton = `<button class="boton chico" data-mesa="${m.id}" data-estado="Reservada">Reservar</button>`;
    if (m.estado === "Reservada") boton = `<button class="boton chico" data-mesa="${m.id}" data-estado="Libre">Quitar reserva</button>`;
    return `
      <div class="mesa ${m.estado.toLowerCase()}">
        <strong>Mesa ${m.numero}</strong>
        <small>${m.capacidad} personas</small>
        <span class="estado">${m.estado}</span>
        ${boton}
      </div>`;
  }).join("");
}

$("#mesas").addEventListener("click", (evento) => {
  const boton = evento.target.closest("button");
  if (!boton) return;
  intentar(async () => {
    await api(`/mesas/${boton.dataset.mesa}/estado`, "PUT", { estado: boton.dataset.estado });
    await cargarMesas();
  });
});

// ------------------------------------------------------------------ menu

async function cargarMenu() {
  estado.platos = await api("/platos");

  $("#filtros-menu").innerHTML = ["Todos", "Entrada", "Fondo", "Postre", "Bebida"].map((c) =>
    `<button class="filtro ${c === estado.filtroMenu ? "activo" : ""}" data-filtro="${c}">${c === "Todos" ? c : c + "s"}</button>`).join("");

  const visibles = estado.platos.filter((p) => estado.filtroMenu === "Todos" || p.categoria === estado.filtroMenu);
  $("#tabla-menu").innerHTML = visibles.map((p) => `
    <tr class="${p.disponible ? "" : "agotado"}">
      <td><strong>${esc(p.nombre)}</strong><small>${esc(p.descripcion)}</small></td>
      <td>${p.categoria}</td>
      <td>${etiquetasPlato(p).map((e) => `<span class="etiqueta">${e}</span>`).join("")}</td>
      <td class="derecha">${pesos(p.precio)}</td>
      <td>
        <label class="interruptor" title="Disponible">
          <input type="checkbox" data-disponible="${p.id}" ${p.disponible ? "checked" : ""} aria-label="Disponible">
          <span></span>
        </label>
      </td>
      <td class="derecha">
        <button class="boton chico" data-editar="${p.id}">Editar</button>
        <button class="boton texto chico" data-eliminar="${p.id}">Eliminar</button>
      </td>
    </tr>`).join("") || `<tr><td colspan="6" class="vacio">No hay platos en esta categoría.</td></tr>`;
}

$("#filtros-menu").addEventListener("click", (evento) => {
  const boton = evento.target.closest("[data-filtro]");
  if (!boton) return;
  estado.filtroMenu = boton.dataset.filtro;
  intentar(cargarMenu);
});

function abrirPlato(plato) {
  estado.platoEditando = plato;
  const f = $("#form-plato");
  f.reset();
  $("#titulo-plato").textContent = plato ? "Editar plato" : "Nuevo plato";
  if (plato) {
    f.nombre.value = plato.nombre;
    f.descripcion.value = plato.descripcion;
    f.categoria.value = plato.categoria;
    f.precio.value = plato.precio;
    f.picante.value = plato.picante;
    f.vegetariano.checked = plato.vegetariano;
    f.sinGluten.checked = plato.sinGluten;
  }
  $("#dlg-plato").showModal();
}

$("#btn-nuevo-plato").addEventListener("click", () => abrirPlato(null));

$("#tabla-menu").addEventListener("click", (evento) => {
  const boton = evento.target.closest("button");
  if (!boton) return;
  const id = Number(boton.dataset.editar || boton.dataset.eliminar);
  const plato = estado.platos.find((p) => p.id === id);
  if (boton.dataset.editar) return abrirPlato(plato);
  if (confirm(`¿Eliminar "${plato.nombre}" del menú?`)) {
    intentar(async () => {
      await api("/platos/" + id, "DELETE");
      await cargarMenu();
    });
  }
});

$("#tabla-menu").addEventListener("change", (evento) => {
  const id = Number(evento.target.dataset.disponible);
  if (!id) return;
  const plato = estado.platos.find((p) => p.id === id);
  intentar(async () => {
    await api("/platos/" + id, "PUT", { ...plato, disponible: evento.target.checked });
    await cargarMenu();
  });
});

$("#form-plato").addEventListener("submit", (evento) => {
  evento.preventDefault();
  const f = evento.target;
  const editando = estado.platoEditando;
  const datos = {
    nombre: f.nombre.value.trim(),
    descripcion: f.descripcion.value.trim(),
    categoria: f.categoria.value,
    precio: Number(f.precio.value),
    picante: Number(f.picante.value),
    vegetariano: f.vegetariano.checked,
    sinGluten: f.sinGluten.checked,
    disponible: editando ? editando.disponible : true,
  };
  intentar(async () => {
    if (editando) await api("/platos/" + editando.id, "PUT", datos);
    else await api("/platos", "POST", datos);
    $("#dlg-plato").close();
    avisar(editando ? "Plato actualizado." : "Plato agregado al menú.");
    await cargarMenu();
  });
});

// ---------------------------------------------------------- recomendador

$("#form-recomendar").addEventListener("submit", (evento) => {
  evento.preventDefault();
  const f = evento.target;
  intentar(async () => {
    const platos = await api("/recomendar", "POST", {
      vegetariano: f.vegetariano.checked,
      sinGluten: f.sinGluten.checked,
      picanteMaximo: Number(f.picanteMaximo.value),
      categoria: f.categoria.value,
      presupuesto: Number(f.presupuesto.value) || 0,
    });
    $("#recomendaciones").innerHTML = platos.length
      ? platos.map((p, i) => `
          <article class="recomendado ${i === 0 ? "primero" : ""}">
            <span class="etiqueta ${i === 0 ? "oscura" : "gris"}">${i === 0 ? "Mejor opción" : p.categoria}</span>
            <h3>${esc(p.nombre)}</h3>
            <p>${esc(p.descripcion)} · ${p.minutos} min</p>
            <span class="precio">${pesos(p.precio)}</span>
            ${p.motivos.map((m) => `<span class="etiqueta">${esc(m)}</span>`).join("")}
          </article>`).join("")
      : `<p class="vacio">Ningún plato disponible cumple con todo eso. Prueba con menos condiciones.</p>`;
  });
});

// ---------------------------------------------------------------- inicio

document.querySelectorAll("[data-cerrar]").forEach((boton) =>
  boton.addEventListener("click", () => boton.closest("dialog").close()));

$("#local").addEventListener("change", (evento) => {
  estado.local = estado.locales.find((l) => l.id === Number(evento.target.value));
  recargar();
});

window.addEventListener("hashchange", () => mostrarVista(location.hash.slice(1)));

$("#btn-salir").addEventListener("click", () => intentar(async () => {
  await api("/logout", "POST");
  location.href = "/login.html";
}));

intentar(async () => {
  $("#usuario-actual").textContent = (await api("/sesion")).nombre;
  estado.locales = await api("/locales");
  estado.local = estado.locales[0];
  $("#local").innerHTML = estado.locales.map((l) =>
    `<option value="${l.id}">${esc(l.nombre)} (${l.tipo})</option>`).join("");
  mostrarVista(location.hash.slice(1) || "inicio");
});

// Refresca solo las pantallas que cambian con el trabajo de otros (cocina, caja).
setInterval(() => {
  const hayVentanaAbierta = document.querySelector("dialog[open]");
  if (!hayVentanaAbierta && ["inicio", "pedidos", "mesas"].includes(estado.vista)) recargar();
}, 10000);
