// Caja: cobrar los pedidos y ver las ventas del dia.
// El permiso y el total los decide el servidor; aqui solo se dibuja.

// Dialogo "Cobrar pedido".
class DialogoCobro {
  constructor(pantalla) {
    this.pantalla = pantalla;
    this.dialogo = pantalla.porId('dlg-cobro');
    this.formulario = new Formulario('form-cobro', () => this.cobrar());
    this.formulario.campo('medio').onchange = () => this.calcular();
    this.formulario.campo('recibido').oninput = () => this.calcular();
    pantalla.porId('cancelar-cobro').onclick = () => this.dialogo.close();
  }

  llenar(medios) {
    this.formulario.campo('medio').replaceChildren(...medios.map((m) => el('option', { value: m, texto: m })));
  }

  abrir(pedido) {
    const p = this.pantalla;
    this.pedido = pedido;
    this.formulario.limpiar();
    p.mensaje('error-cobro', '');
    p.porId('titulo-cobro').textContent = `Cobrar pedido ${pedido.id} · ${pedido.cliente}`;
    p.porId('detalle-cobro').replaceChildren(...p.renglones(pedido));
    p.porId('total-cobro').textContent = pesos(pedido.total);
    this.calcular();
    this.dialogo.showModal();
    this.formulario.campo('recibido').focus();
  }

  enEfectivo() { return this.formulario.campo('medio').value === 'Efectivo'; }

  // Muestra el vuelto, o cuanto falta, mientras se escribe el monto.
  calcular() {
    const efectivo = this.enEfectivo(), escrito = this.formulario.texto('recibido');
    const diferencia = Number(escrito) - this.pedido.total;
    this.pantalla.porId('campo-recibido').hidden = !efectivo;
    this.formulario.marcar(this.formulario.campo('recibido'), true);  // al corregir el monto se quita el error
    const caja = this.pantalla.porId('vuelto');
    caja.hidden = !efectivo || escrito === '';
    caja.textContent = diferencia < 0 ? `Faltan ${pesos(-diferencia)}` : `Vuelto: ${pesos(diferencia)}`;
  }

  async cobrar() {
    const f = this.formulario, p = this.pantalla;
    const recibido = this.enEfectivo() ? Number(f.texto('recibido')) : null;
    if (this.enEfectivo() && !f.validar({
      recibido: Validador.obligatorio((v) => /^\d+$/.test(v) && Number(v) >= this.pedido.total, 'El monto no alcanza para pagar el pedido'),
    })) return;
    try {
      const { mensaje } = await p.api.pedir('cobrar', { pedidoId: this.pedido.id, medio: f.campo('medio').value, recibido });
      this.dialogo.close();
      p.mensaje('aviso-caja', mensaje, true);  // queda a la vista: dice el vuelto que hay que entregar
      await p.intentar(() => p.cargar());
    } catch (err) {
      p.mensaje('error-cobro', err.message);
    }
  }
}

class PantallaCaja extends PantallaConSesion {
  static FASES = { Preparacion: 'En preparación', Cocinando: 'Cocinando', Listo: 'Listo' };

  constructor() {
    super('caja');
    this.dialogo = new DialogoCobro(this);
    this.intentar(async () => {
      const { sesion } = await this.api.pedir('sesion');
      if (sesion.puedeAuditar) this.porId('titulo-ventas').textContent = 'Ventas de hoy (todos los cajeros)';
      const datos = await this.api.pedir('caja');
      this.dialogo.llenar(datos.medios);
      this.dibujar(datos);
      setInterval(() => this.cargar().catch(() => {}), 10000);
    });
  }

  async cargar() { this.dibujar(await this.api.pedir('caja')); }

  dibujar({ porCobrar, pagos, medios }) {
    const suma = (lista) => lista.reduce((total, x) => total + x.total, 0);
    const vacio = (texto) => [el('p', { class: 'vacio', texto })];
    const renglon = (texto, monto) => el('div', { class: 'renglon' }, el('span', {}, ...[texto].flat()), el('strong', { texto: pesos(monto) }));

    this.porId('resumen').textContent = `${porCobrar.length} por cobrar · ${pesos(suma(porCobrar))}`;
    // Primero los que ya estan listos; dentro de cada grupo, el mas antiguo arriba.
    const orden = [...porCobrar].sort((a, b) => (b.estado === 'Listo') - (a.estado === 'Listo') || a.id - b.id);
    this.porId('cuentas').replaceChildren(...(orden.length ? orden.map((p) => this.cuenta(p)) : vacio('No hay pedidos por cobrar')));

    this.porId('totales').replaceChildren(
      el('div', { class: 'numero' }, el('span', { texto: pagos.length === 1 ? '1 pedido cobrado' : `${pagos.length} pedidos cobrados` }), el('strong', { texto: pesos(suma(pagos)) })),
      ...medios.map((m) => renglon(m, suma(pagos.filter((g) => g.medio === m)))));
    this.porId('cobros').replaceChildren(...(pagos.length ? pagos.slice(0, 10).map((g) =>
      renglon([`Pedido ${g.pedido} · ${g.cliente}`, el('small', { texto: `${g.hora} · ${g.medio} · ${g.cajero}` })], g.total)) : vacio('Todavía no hay cobros hoy')));
  }

  // Los platos de un pedido, cada uno con su subtotal.
  renglones(p) {
    return p.items.map((i) => el('div', { class: 'renglon' }, el('span', { texto: `${i.cantidad} × ${i.nombre}` }), el('span', { texto: pesos(i.subtotal) })));
  }

  cuenta(p) {
    const boton = el('button', { class: 'boton primario ancho', type: 'button', texto: 'Cobrar ' + pesos(p.total), 'aria-label': `Cobrar el pedido ${p.id}, ${pesos(p.total)}` });
    boton.onclick = () => this.dialogo.abrir(p);
    return el('article', { class: 'recomendado' },
      el('span', { class: 'etiqueta' + (p.estado === 'Listo' ? '' : ' gris'), texto: PantallaCaja.FASES[p.estado] }),
      el('h3', { texto: `Pedido ${p.id} · ${p.cliente}` }), ...this.renglones(p), boton);
  }
}

new PantallaCaja();
