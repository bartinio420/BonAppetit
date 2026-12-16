// Calificar los platos de los pedidos que ya estan listos.

// Un plato por calificar: recuerda la nota que se va eligiendo y la guarda.
class FichaCalificar {
  constructor(valoracion, api) {
    this.valoracion = valoracion;
    this.api = api;
    this.nota = valoracion.calificacion ?? 0;  // 0 = aun sin elegir
    this.aviso = el('span', { class: 'msg-estrellas' });
    this.estrellas = [1, 2, 3, 4, 5].map((n) => {
      const b = el('button', { type: 'button', class: 'estrella', 'aria-label': `${n} de 5`, texto: '★' });
      b.onclick = () => this.elegir(n);
      return b;
    });
    this.comentario = el('textarea', { name: 'comentario', maxlength: 500, placeholder: 'Cuéntanos qué te pareció (opcional)' });
    this.comentario.value = valoracion.comentario ?? '';
    this.boton = el('button', { class: 'boton chico primario', type: 'button', texto: 'Guardar opinión' });
    this.boton.onclick = () => this.guardar();
    this.elegir(this.nota);
  }

  elegir(nota) {
    this.nota = nota;
    this.estrellas.forEach((b, i) => b.classList.toggle('on', i < nota));
    this.aviso.textContent = '';
  }

  async guardar() {
    if (!this.nota) { this.aviso.textContent = 'Elige una calificación'; return; }
    try {
      await this.api.pedir('valorar', { platoId: this.valoracion.id, calificacion: this.nota, comentario: this.comentario.value });
      this.valoracion.calificacion = this.nota;  // asi se ve la nota nueva si vuelve a abrir el pedido
      this.valoracion.comentario = this.comentario.value;
      this.boton.textContent = 'Guardado ✓';
    } catch (err) {
      this.aviso.textContent = err.message;
    }
  }

  elemento() {
    const v = this.valoracion;
    return el('article', { class: 'fila-calificar' }, new VistaPlato(v).foto(),
      el('div', { class: 'fila-nombre' }, el('strong', { texto: v.nombre }), el('span', { class: 'suave', texto: v.categoria }),
        el('span', { class: 'suave', texto: pesos(v.precio) })),
      el('div', { class: 'fila-opinion' }, el('div', { class: 'estrellas' }, ...this.estrellas, this.aviso), this.comentario, this.boton));
  }
}

class PantallaCalificar extends PantallaConSesion {
  constructor() {
    super('cal');
    this.pedidos = this.porId('pedidos');
    this.platos = this.porId('platos');
    this.porId('volver').onclick = () => this.ver(false);
    this.intentar(() => this.cargar());
  }

  // Solo los pedidos Listo y, de ellos, los platos que se pueden calificar.
  async cargar() {
    const [{ pedidos }, { menu }] = await Promise.all([this.api.pedir('pedidos'), this.api.pedir('menu')]);
    const porPlato = new Map(menu.map((v) => [v.id, v]));
    const listos = pedidos
      .map((p) => ({ ...p, items: p.items.filter((i) => porPlato.has(i.plato_id)) }))
      .filter((p) => p.estado === 'Listo' && p.items.length);
    this.pedidos.replaceChildren(...(listos.length ? listos.map((p) => this.botonPedido(p, porPlato))
      : [el('p', { class: 'suave', texto: 'Aún no tienes pedidos listos, por eso no puedes calificar ni modificar calificaciones.' })]));
  }

  botonPedido(p, porPlato) {
    const b = el('button', { class: 'recomendado', type: 'button', style: 'text-align:left;cursor:pointer;font:inherit' },
      el('span', { class: 'etiqueta gris', texto: `Pedido ${p.id} · ${p.creado}` }),
      el('ul', {}, ...p.items.map((i) => el('li', { texto: `${i.cantidad} × ${i.nombre}` }))),
      el('span', { class: 'etiqueta', texto: 'Calificar este pedido' }));
    b.onclick = () => this.abrir(p, porPlato);
    return b;
  }

  abrir(p, porPlato) {
    const fichas = p.items.map((i) => new FichaCalificar(porPlato.get(i.plato_id), this.api));
    this.platos.replaceChildren(el('h2', { texto: `Pedido ${p.id}` }), ...fichas.map((f) => f.elemento()));
    this.ver(true);
  }

  // Alterna entre la lista de pedidos y los platos de uno.
  ver(unPedido) {
    this.pedidos.hidden = unPedido;
    this.platos.hidden = !unPedido;
    this.porId('volver').hidden = !unPedido;
  }
}

new PantallaCalificar();
