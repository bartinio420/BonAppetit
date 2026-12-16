// Platos para ti: las recomendaciones del cliente, con filtro por tipo de plato.
class PantallaRecomendador extends PantallaConSesion {
  constructor() {
    super('reco');
    this.lista = this.porId('lista');
    this.filtros = this.porId('filtros');
    this.filtros.onclick = (e) => {
      const b = e.target.closest('[data-categoria]');
      if (b) this.elegirCategoria(b);
    };
    this.recomendar('');
  }

  elegirCategoria(boton) {
    this.filtros.querySelectorAll('.filtro').forEach((b) => {
      b.classList.toggle('activo', b === boton);
      b.setAttribute('aria-pressed', String(b === boton));
    });
    this.recomendar(boton.dataset.categoria);
  }

  async recomendar(categoria) {
    await this.intentar(async () => {
      const { recomendaciones } = await this.api.pedir('recomendar', { categoria });
      this.lista.replaceChildren(...(recomendaciones.length ? recomendaciones.map((r) => this.tarjeta(r))
        : [el('p', { class: 'vacio', texto: 'No hay platos que cumplan con tu perfil. Revisa tus preferencias o prueba otro tipo de plato.' })]));
      if (recomendaciones.length) this.lista.firstElementChild.classList.add('primero');
    });
  }

  tarjeta(r) {
    return new VistaPlato(r).tarjeta(el('div', {}, ...r.motivos.map((m) => el('span', { class: 'etiqueta gris', texto: m }))),
      el('p', { class: 'puntaje', texto: `Afinidad ${r.puntaje}%` }));
  }
}

new PantallaRecomendador();
