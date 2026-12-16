// Carta de cada local, con filtro por categoria.
class PantallaCarta extends PantallaConSesion {
  constructor() {
    super('carta');
    this.lista = this.porId('lista');
    this.filtros = this.porId('filtros');
    this.carta = [];
    this.alergenos = [];
    document.querySelector('.elegir-local').onclick = (e) => {
      const b = e.target.closest('[data-local]');
      if (b) this.elegirLocal(b.dataset.local);
    };
    this.porId('volver').onclick = () => this.volver();
  }

  async elegirLocal(local) {
    this.porId('seleccion').hidden = true;
    this.porId('volver').hidden = false;
    await this.intentar(async () => {
      this.alergenos = (await this.api.pedir('alergenos')).alergenos;
      this.carta = (await this.api.pedir('carta&local=' + local)).carta;
      this.dibujarFiltros();
      this.dibujar('');
    });
  }

  dibujarFiltros() {
    const categorias = ['', ...new Set(this.carta.map((p) => p.categoria))];
    this.filtros.replaceChildren(...categorias.map((c) => {
      const b = el('button', { type: 'button', class: 'filtro', 'data-cat': c, texto: c || 'Todos' });
      b.onclick = () => this.dibujar(c);
      return b;
    }));
    this.filtros.hidden = false;
  }

  // Categoria vacia = todos los platos.
  dibujar(categoria) {
    const platos = this.carta.filter((p) => !categoria || p.categoria === categoria);
    this.lista.replaceChildren(...(platos.length ? platos.map((p) => new VistaPlato(p).tarjeta(this.etiquetas(p), this.avisoAlergenos(p)))
      : [el('p', { class: 'vacio', texto: 'Este local aún no tiene platos en su carta.' })]));
    this.filtros.querySelectorAll('.filtro').forEach((b) => b.classList.toggle('activo', b.dataset.cat === categoria));
  }

  etiquetas(p) {
    return el('div', {}, ...(p.vegetariano ? [el('span', { class: 'etiqueta gris', texto: 'Vegetariano' })] : []),
      ...(p.sin_gluten ? [el('span', { class: 'etiqueta gris', texto: 'Sin gluten' })] : []));
  }

  // Si Cocina aun no reviso el plato se dice: callarlo haria creer que no tiene alergenos.
  avisoAlergenos(p) {
    const nombres = this.alergenos.filter((a) => p.alergenos.includes(a.id)).map((a) => a.nombre).join(', ');
    return el('p', { class: 'suave', texto: `Alérgenos: ${nombres || 'ninguno registrado'}${p.validado ? '' : ' · sin confirmar por Cocina'}` });
  }

  volver() {
    this.porId('seleccion').hidden = false;
    this.porId('volver').hidden = true;
    this.filtros.hidden = true;
    this.lista.replaceChildren();
    this.error('');
  }
}

new PantallaCarta();
