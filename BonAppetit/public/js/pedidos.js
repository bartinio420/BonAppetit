// Flujo de pedidos (Preparación → Cocinando → Listo). Lo ven todos los roles; el servidor decide quién crea y quién avanza.
class PantallaPedidos extends PantallaConSesion {
  static FASES = [
    { estado: 'Preparacion', titulo: 'Preparación', boton: 'Pasar a Cocinando' },
    { estado: 'Cocinando', titulo: 'Cocinando', boton: 'Marcar como listo' },
    { estado: 'Listo', titulo: 'Listo' },
  ];

  constructor() {
    super('pedidos');
    this.formulario = new Formulario('form-pedido', () => this.crear());
    this.porId('abrir-form').onclick = () => { this.ver(true); this.intentar(() => this.cargarPlatos()); };
    this.porId('volver').onclick = () => this.ver(false);
    this.intentar(() => this.iniciar());
  }

  async iniciar() {
    this.sesion = (await this.api.pedir('sesion')).sesion;
    if (this.sesion.rol === 'Cliente') this.porId('subtitulo').textContent = 'Solo ves los pedidos hechos con tu código';
    this.ver(false);
    await this.cargar();
    setInterval(() => (this.formulario.form.hidden ? this.cargar() : this.cargarPlatos()).catch(() => {}), 10000);
  }

  // Los platos que se pueden pedir. Se vuelven a leer al abrir el formulario y mientras esta abierto, asi aparece un plato recien creado.
  async cargarPlatos() {
    const { platos } = await this.api.pedir('platos-pedido');
    const version = JSON.stringify(platos);
    if (version === this.versionPlatos) return;  // sin cambios: no se toca lo que se esta escribiendo
    this.versionPlatos = version;
    const lineas = this.porId('lineas');
    const cantidades = Object.fromEntries([...lineas.querySelectorAll('[data-plato]')].map((i) => [i.dataset.plato, i.value]));
    lineas.replaceChildren(...platos.map((p) => {
      const cantidad = el('input', { type: 'number', min: 0, max: 20, value: 0, 'data-plato': p.id, 'aria-label': 'Cantidad de ' + p.nombre });
      if (cantidades[p.id]) cantidad.value = cantidades[p.id];  // no como atributo: al limpiar el formulario debe volver a 0
      return el('label', {}, `${p.nombre} · ${pesos(p.precio)}`, cantidad);
    }));
  }

  // Alterna entre el formulario de pedido nuevo y el flujo.
  ver(nuevo) {
    this.formulario.form.hidden = !nuevo;
    this.porId('flujo').hidden = nuevo;
    this.porId('volver').hidden = !nuevo;
    this.porId('abrir-form').hidden = nuevo || !this.sesion.puedeCrearPedidos;
  }

  async cargar() {
    const { pedidos } = await this.api.pedir('pedidos');
    this.porId('flujo').replaceChildren(...PantallaPedidos.FASES.map((fase) => {
      const lista = pedidos.filter((p) => p.estado === fase.estado);
      return el('section', {}, el('h2', { texto: `${fase.titulo} (${lista.length})` }),
        ...(lista.length ? lista.map((p) => this.tarjeta(p, fase)) : [el('p', { class: 'suave', texto: 'Sin pedidos' })]));
    }));
  }

  tarjeta(p, fase) {
    const hijos = [
      el('span', { class: 'etiqueta gris', texto: `Pedido ${p.id} · ${p.creado}` }),
      el('h3', { texto: `${p.cliente} (código ${p.cliente_id ?? '—'})` }),
      el('ul', {}, ...p.items.map((i) => el('li', { texto: `${i.cantidad} × ${i.nombre}` }))),
    ];
    if (this.sesion.puedeAvanzarPedidos && fase.boton) {
      const b = el('button', { class: 'boton chico primario', type: 'button', texto: fase.boton });
      b.onclick = () => this.avanzar(p);
      hijos.push(b);
    }
    if (this.sesion.rol === 'Cliente' && p.estado === 'Listo') {
      hijos.push(el('a', { class: 'boton chico', href: 'calificar.html', texto: 'Calificar' }));
    }
    return el('article', { class: 'recomendado' }, ...hijos);
  }

  async avanzar(p) {
    await this.intentar(async () => {
      await this.api.pedir('pedido-avanzar', { pedidoId: p.id });
      await this.cargar();
    });
  }

  async crear() {
    const f = this.formulario;
    const clienteId = Number(f.texto('clienteId'));
    const items = [...f.form.querySelectorAll('[data-plato]')]
      .map((i) => ({ platoId: Number(i.dataset.plato), cantidad: Number(i.value) })).filter((i) => i.cantidad > 0);
    if (!f.marcar(f.campo('clienteId'), clienteId > 0)) return;
    if (!items.length) return this.error('Agregue al menos un plato al pedido');
    await this.intentar(async () => {
      const { mensaje } = await this.api.pedir('pedido', { clienteId, items });
      f.limpiar();
      this.avisar(mensaje);
      this.ver(false);
      await this.cargar();
    });
  }
}

new PantallaPedidos();
