// Pantalla del cliente: menu y recomendador, con la misma estructura que la del personal.
// Los datos vienen de MySQL a traves de la API; las reglas del recomendador estan en C++.

const $ = (selector) => document.querySelector(selector);

const estado = { platos: [], vista: "menu", filtro: "Todos" };

const TITULOS = {
  menu: ["Menú", "Lo que tenemos hoy"],
  recomendador: ["Recomendador", "Te sugerimos platos según lo que buscas"],
};
const PICANTE = ["", "Picante suave", "Picante medio", "Muy picante"];

const pesos = (n) => "$" + Number(n).toLocaleString("es-CL");
const esc = (texto) => String(texto).replace(/[&<>"']/g, (c) =>
  ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));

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
  if (respuesta.status === 401) location.href = "/login.html";
  const cuerpo = await respuesta.json().catch(() => ({}));
  if (!respuesta.ok) throw new Error(cuerpo.error || "Ocurrió un error");
  return cuerpo;
}

let temporizadorAviso;
async function intentar(accion) {
  try {
    await accion();
  } catch (e) {
    const caja = $("#aviso");
    caja.textContent = e.message;
    caja.hidden = false;
    clearTimeout(temporizadorAviso);
    temporizadorAviso = setTimeout(() => (caja.hidden = true), 4000);
  }
}

function tarjeta(p, destacado, titulo) {
  const etiquetas = [];
  if (p.vegetariano) etiquetas.push("Vegetariano");
  if (p.sinGluten) etiquetas.push("Sin gluten");
  if (p.picante > 0) etiquetas.push(PICANTE[p.picante]);
  return `
    <article class="recomendado ${destacado ? "primero" : ""}">
      <span class="etiqueta ${destacado ? "oscura" : "gris"}">${esc(titulo)}</span>
      <h3>${esc(p.nombre)}</h3>
      <p>${esc(p.descripcion)} · ${p.minutos} min</p>
      <span class="precio">${pesos(p.precio)}</span>
      ${[...etiquetas, ...(p.motivos || [])].map((e) => `<span class="etiqueta">${esc(e)}</span>`).join("")}
    </article>`;
}

// ------------------------------------------------------------ navegacion

function mostrarVista(nombre) {
  if (!TITULOS[nombre]) nombre = "menu";
  estado.vista = nombre;
  document.querySelectorAll(".vista").forEach((v) => (v.hidden = v.id !== "vista-" + nombre));
  document.querySelectorAll("#menu-lateral a").forEach((a) =>
    a.classList.toggle("activo", a.dataset.vista === nombre));
  $("#titulo-vista").textContent = TITULOS[nombre][0];
  $("#subtitulo-vista").textContent = TITULOS[nombre][1];
}

window.addEventListener("hashchange", () => mostrarVista(location.hash.slice(1)));

// ------------------------------------------------------------------ menu

function dibujarMenu() {
  $("#filtros-menu").innerHTML = ["Todos", "Entrada", "Fondo", "Postre", "Bebida"].map((c) =>
    `<button class="filtro ${c === estado.filtro ? "activo" : ""}" data-filtro="${c}">${c === "Todos" ? c : c + "s"}</button>`).join("");

  const visibles = estado.platos.filter((p) =>
    p.disponible && (estado.filtro === "Todos" || p.categoria === estado.filtro));
  $("#menu-cliente").innerHTML = visibles.length
    ? visibles.map((p) => tarjeta(p, false, p.categoria)).join("")
    : `<p class="vacio">Por ahora no hay platos disponibles en esta categoría.</p>`;
}

$("#filtros-menu").addEventListener("click", (evento) => {
  const boton = evento.target.closest("[data-filtro]");
  if (!boton) return;
  estado.filtro = boton.dataset.filtro;
  dibujarMenu();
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
      ? platos.map((p, i) => tarjeta(p, i === 0, i === 0 ? "Mejor opción" : p.categoria)).join("")
      : `<p class="vacio">Ningún plato disponible cumple con todo eso. Prueba con menos condiciones.</p>`;
  });
});

// ---------------------------------------------------------------- inicio

$("#btn-salir").addEventListener("click", () => intentar(async () => {
  await api("/logout", "POST");
  location.href = "/login.html";
}));

intentar(async () => {
  const [sesion, platos] = await Promise.all([api("/sesion"), api("/platos")]);
  $("#usuario-actual").textContent = "Hola, " + sesion.nombre;
  estado.platos = platos;
  dibujarMenu();
  mostrarVista(location.hash.slice(1) || "menu");
});
