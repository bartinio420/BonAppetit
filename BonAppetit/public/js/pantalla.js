// Lo que comparten las paginas: la clase Pantalla (cada pagina es una subclase), la barra lateral y la vista de un plato.

// Crea un elemento sin usar innerHTML: el texto de usuarios (comentarios, nombres) nunca se interpreta como HTML.
function el(etiqueta, atributos = {}, ...hijos) {
  const e = document.createElement(etiqueta);
  for (const [k, v] of Object.entries(atributos)) k === 'texto' ? (e.textContent = v) : e.setAttribute(k, v);
  e.append(...hijos);
  return e;
}

const pesos = (n) => '$' + Number(n).toLocaleString('es-CL');

class Pantalla {
  // nombre: con el se forman los id de sus mensajes (error-<nombre> y aviso-<nombre>)
  constructor(nombre) {
    this.nombre = nombre;
    this.api = new Api();
  }

  porId(id) { return document.getElementById(id); }

  // Escribe un mensaje en la pagina (en rojo, o en verde si ok); vacio lo esconde.
  mensaje(id, texto, ok = false) {
    const p = this.porId(id);
    p.textContent = texto;
    p.classList.toggle('ok', ok);
    p.hidden = !texto;
  }

  error(texto) { this.mensaje('error-' + this.nombre, texto); }

  avisar(texto) {
    const id = 'aviso-' + this.nombre;
    this.mensaje(id, texto, true);
    setTimeout(() => this.mensaje(id, ''), 3500);
  }

  // Ejecuta una accion y muestra en la pagina el error que devuelva el servidor (403, 409...).
  async intentar(accion) {
    this.error('');
    try { await accion(); } catch (err) { this.error(err.message); }
  }
}

// Pagina que necesita sesion: lleva la barra lateral.
class PantallaConSesion extends Pantalla {
  constructor(nombre) {
    super(nombre);
    new BarraLateral(this.api).dibujar();
  }
}

// Menu lateral: enlaces segun el rol y los permisos del cargo, y cerrar sesion.
class BarraLateral {
  constructor(api) { this.api = api; }

  // Unico lugar donde se define el menu.
  enlaces(sesion) {
    if (sesion.rol !== 'Personal') {
      return [['carta.html', 'Carta'], ['pedidos.html', 'Mis pedidos'], ['recomendador.html', 'Recomendador'], ['calificar.html', 'Calificar platos'], ['perfil.html', 'Mi perfil']];
    }
    return [
      ...(sesion.puedeCobrar ? [['caja.html', 'Caja']] : []),
      ['pedidos.html', 'Pedidos'],
      ...(sesion.puedeValidarAlergenos ? [['cocina.html', 'Validación']] : []),
      ['personal.html', sesion.puedeGestionar ? 'Personal' : 'Mis datos'],
      ...(sesion.puedeAuditar ? [['admin.html', 'Administración']] : []),
    ];
  }

  async dibujar() {
    const actual = location.pathname.split('/').pop();
    const nav = el('nav', { 'aria-label': 'Menú principal' });
    const salir = el('button', { class: 'boton primario ancho', type: 'button', texto: 'Cerrar sesión' });
    salir.onclick = () => this.cerrarSesion();
    const pie = el('div', { class: 'pie-lateral' }, salir);
    const marca = el('div', { class: 'marca' }, el('img', { src: 'img/logo.png', alt: 'Bon Appetit' }));
    document.body.prepend(el('aside', { class: 'lateral' }, marca, nav, pie));
    try {
      const { sesion } = await this.api.pedir('sesion');
      if (sesion.rol === 'Cliente') pie.prepend(el('p', { class: 'codigo-cliente', texto: 'Mi código: ' + sesion.id }));
      for (const [href, texto] of this.enlaces(sesion)) {
        nav.append(el('a', { href, texto, ...(href === actual ? { class: 'activo', 'aria-current': 'page' } : {}) }));
      }
    } catch { /* sin sesion, Api ya redirige al login */ }
  }

  async cerrarSesion() {
    await this.api.pedir('logout', {}).catch(() => {});
    location.href = 'login.html';
  }
}

// Como se ve un plato.
class VistaPlato {
  constructor(plato) { this.plato = plato; }

  // img/platos/<id>.jpg; si aun no existe, se muestra un recuadro neutro con el logo.
  foto() {
    const img = el('img', { src: `img/platos/${this.plato.id}.jpg`, alt: this.plato.nombre, loading: 'lazy' });
    const caja = el('div', { class: 'foto-plato' }, img);
    img.onerror = () => { img.remove(); caja.classList.add('sin-foto'); };
    return caja;
  }

  // Tarjeta (carta y recomendador): foto, nombre, descripcion, precio y etiquetas.
  tarjeta(...extras) {
    const p = this.plato;
    return el('article', { class: 'plato-card' }, this.foto(),
      el('div', { class: 'plato-info' },
        el('h3', { texto: p.nombre }),
        el('p', { class: 'suave', texto: p.descripcion }),
        el('div', { class: 'plato-pie' }, el('span', { class: 'precio', texto: pesos(p.precio) }), el('span', { class: 'etiqueta', texto: p.categoria })),
        ...extras));
  }
}
