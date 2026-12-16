// Pantalla de Cocina: revisar y validar los alergenos de cada plato.
// El permiso lo decide el servidor (cargo Cocina); aqui solo se dibuja.
class PantallaCocina extends PantallaConSesion {
  constructor() {
    super('cocina');
    this.platos = [];
    this.alergenos = [];
    this.soloPendientes = false;
    this.editando = null;  // plato abierto en el dialogo
    this.dialogo = this.porId('dlg-plato');
    this.porId('pestanas').onclick = (e) => {
      const b = e.target.closest('[data-vista]');
      if (b) this.elegirVista(b);
    };
    this.porId('cancelar-plato').onclick = () => this.dialogo.close();
    this.porId('form-plato').addEventListener('submit', (e) => { e.preventDefault(); this.validar(); });
    this.intentar(async () => {
      this.alergenos = (await this.api.pedir('alergenos')).alergenos;
      await this.cargar();
    });
  }

  async cargar() {
    this.platos = (await this.api.pedir('cocina')).platos;
    this.dibujar();
  }

  elegirVista(boton) {
    this.soloPendientes = boton.dataset.vista === 'pendientes';
    for (const b of this.porId('pestanas').children) {
      b.classList.toggle('activo', b === boton);
      b.setAttribute('aria-selected', String(b === boton));
    }
    this.dibujar();
  }

  dibujar() {
    const pendientes = this.platos.filter((p) => !p.validado);
    this.porId('resumen').textContent = `${this.platos.length - pendientes.length} de ${this.platos.length} platos validados`;
    this.porId('n-pendientes').textContent = pendientes.length;
    const lista = this.soloPendientes ? pendientes : this.platos;
    this.porId('tb').replaceChildren(...(lista.length ? lista.map((p) => this.fila(p))
      : [el('tr', {}, el('td', { colspan: '4', class: 'vacio', texto: 'No hay platos pendientes. Todo está validado.' }))]));
  }

  fila(p) {
    const texto = p.validado ? 'Revisar' : 'Validar';
    const boton = el('button', { class: 'boton chico' + (p.validado ? '' : ' primario'), type: 'button', texto, 'aria-label': `${texto} ${p.nombre}` });
    boton.onclick = () => this.abrir(p);
    return el('tr', {},
      el('td', {}, p.nombre, el('small', { texto: p.categoria })),
      el('td', { texto: this.nombres(p.alergenos) }),
      el('td', {}, el('span', { class: 'etiqueta' + (p.validado ? '' : ' gris'), texto: p.validado ? 'Validado' : 'Sin validar' }),
        ...(p.validado && p.validadoPor ? [el('small', { texto: `${p.validadoPor} · ${p.validadoEn}` })] : [])),
      el('td', { class: 'derecha' }, boton));
  }

  // Nombres de los alergenos con esos ids.
  nombres(ids) {
    return ids.map((id) => this.alergenos.find((a) => a.id === id)?.nombre).filter(Boolean).join(', ') || '—';
  }

  abrir(p) {
    this.editando = p;
    this.porId('titulo-plato').textContent = p.nombre;
    this.mensaje('error-plato', '');
    this.porId('alergenos-plato').replaceChildren(...this.alergenos.map((a) => {
      const marca = el('input', { type: 'checkbox', value: a.id });
      marca.checked = p.alergenos.includes(a.id);
      return el('label', { class: 'check' }, marca, a.nombre);
    }));
    this.dialogo.showModal();  // el foco pasa a la primera casilla y vuelve al boton al cerrar
  }

  async validar() {
    const marcados = [...this.porId('form-plato').querySelectorAll('input:checked')].map((c) => Number(c.value));
    try {
      const { mensaje } = await this.api.pedir('cocina-validar', { platoId: this.editando.id, alergenos: marcados });
      this.dialogo.close();
      this.avisar(mensaje);
      await this.intentar(() => this.cargar());
    } catch (err) {
      this.mensaje('error-plato', err.message);
    }
  }
}

new PantallaCocina();
