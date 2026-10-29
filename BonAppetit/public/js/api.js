// Llamadas a api.php. Siempre manda y recibe JSON.
async function api(accion, datos) {
  const opciones = datos === undefined
    ? {}
    : { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(datos) };
  const r = await fetch('api.php?accion=' + accion, opciones);
  const cuerpo = await r.json().catch(() => ({ ok: false, error: 'Respuesta inválida del servidor' }));
  if (r.status === 401 && accion !== 'login') {  // sesion vencida o sin iniciar
    sessionStorage.setItem('aviso', cuerpo.error || 'Debe iniciar sesión');
    location.href = 'login.html';
  }
  if (!cuerpo.ok) throw new Error(cuerpo.error || 'Error desconocido');
  return cuerpo;
}

// Crea un elemento sin usar innerHTML: el texto de usuarios (comentarios, nombres) nunca se interpreta como HTML.
function el(etiqueta, atributos = {}, ...hijos) {
  const e = document.createElement(etiqueta);
  for (const [k, v] of Object.entries(atributos)) k === 'texto' ? (e.textContent = v) : e.setAttribute(k, v);
  e.append(...hijos);
  return e;
}

const pesos = (n) => '$' + Number(n).toLocaleString('es-CL');

function mostrarError(id, mensaje, ok = false) {
  const p = document.getElementById(id);
  p.textContent = mensaje;
  p.classList.toggle('ok', ok);
  p.hidden = !mensaje;
}

// Barra lateral de las pantallas con sesion: marca la pagina actual y cierra sesion.
function barraLateral(enlaces) {
  const actual = location.pathname.split('/').pop();
  const nav = el('nav');
  for (const [href, texto] of enlaces) nav.append(el('a', { href, texto, ...(href === actual ? { class: 'activo' } : {}) }));
  const salir = el('button', { class: 'boton primario ancho', type: 'button', texto: 'Cerrar sesión' });
  salir.onclick = async () => { await api('logout', {}).catch(() => {}); location.href = 'login.html'; };
  const marca = el('div', { class: 'marca' }, el('img', { src: 'img/logo.png', alt: 'Bon Appetit' }));
  document.body.prepend(el('aside', { class: 'lateral' }, marca, nav, el('div', { class: 'pie-lateral' }, salir)));
}
