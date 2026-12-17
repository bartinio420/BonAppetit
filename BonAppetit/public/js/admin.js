// Administracion: reentrenar la IA, exportar los datos y administrar los platos del menu.

// Datos que entrego el servidor y como se convierten en archivo.
class Reporte {
  constructor({ titulo, columnas, filas }) {
    this.titulo = titulo;
    this.columnas = columnas;
    this.filas = filas;
  }

  escapar(t) {
    return String(t ?? '').replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
  }

  html() {
    // Excel ejecutaria como formula un nombre o un comentario que empiece con = + - @: esa celda se marca como texto.
    const comoTexto = (v) => (/^\s*[=+\-@]/.test(v) ? ` style='mso-number-format:"\\@"'` : '');
    const fila = (celda, valores) => `<tr>${valores.map((v) => `<${celda}${comoTexto(v)}>${this.escapar(v)}</${celda}>`).join('')}</tr>`;
    return `<html><head><meta charset="UTF-8"><title>${this.escapar(this.titulo)}</title></head><body><h2>${this.escapar(this.titulo)}</h2>` +
      `<table border="1" cellspacing="0" cellpadding="4">${fila('th', this.columnas)}${this.filas.map((f) => fila('td', f)).join('')}</table></body></html>`;
  }

  // Excel abre una tabla HTML como hoja de calculo.
  descargarExcel() {
    const enlace = el('a', { href: URL.createObjectURL(new Blob([this.html()], { type: 'application/vnd.ms-excel' })), download: this.titulo + '.xls' });
    enlace.click();
    URL.revokeObjectURL(enlace.href);
  }

  // El PDF sale del dialogo de impresion del navegador ("Guardar como PDF").
  imprimir() {
    const w = window.open('', '_blank');
    if (!w) throw new Error('Permita las ventanas emergentes para exportar a PDF');
    w.document.write(this.html());
    w.document.close();
    w.print();
  }
}

// Dialogo "Nuevo plato" / "Editar plato".
class DialogoPlato {
  constructor(pantalla) {
    this.pantalla = pantalla;
    this.dialogo = pantalla.porId('dlg-plato');
    this.locales = pantalla.porId('locales-plato');
    this.formulario = new Formulario('form-plato', () => this.guardar());
    pantalla.porId('nuevo-plato').onclick = () => this.abrir(null);
    pantalla.porId('cancelar-plato').onclick = () => this.dialogo.close();
  }

  llenar(categorias, locales) {
    this.formulario.campo('categoria').replaceChildren(el('option', { value: '', texto: 'Seleccionar' }),
      ...categorias.map((c) => el('option', { value: c, texto: c })));
    this.locales.replaceChildren(...locales.map((l) => el('label', { class: 'check' }, el('input', { type: 'checkbox', value: l.id }), l.nombre)));
  }

  abrir(plato) {  // null = plato nuevo
    const f = this.formulario;
    this.editando = plato;
    f.limpiar();
    this.pantalla.mensaje('error-plato', '');
    this.pantalla.porId('titulo-plato').textContent = plato ? 'Editar plato' : 'Nuevo plato';
    if (plato) {
      for (const campo of ['nombre', 'descripcion', 'categoria', 'precio']) f.campo(campo).value = plato[campo];
      for (const campo of ['vegetariano', 'sinGluten']) f.campo(campo).checked = plato[campo];
    }
    for (const marca of this.locales.querySelectorAll('input')) marca.checked = !!plato && plato.locales.includes(Number(marca.value));
    this.dialogo.showModal();
    f.campo('nombre').focus();
  }

  async guardar() {
    const p = this.pantalla, f = this.formulario;
    const locales = [...this.locales.querySelectorAll('input:checked')].map((m) => Number(m.value));
    const campos = f.validar({
      nombre: Validador.obligatorio((v) => Validador.nombre(v, 60), 'Ingrese el nombre (2 a 60 caracteres)'),
      categoria: Validador.obligatorio(),
      precio: Validador.obligatorio((v) => /^\d+$/.test(v) && Number(v) >= 1 && Number(v) <= 1000000, 'Ingrese un precio entero entre 1 y 1.000.000'),
    });
    const bien = f.marcar(this.locales, locales.length > 0) && campos;
    if (!bien) return p.mensaje('error-plato', 'Revise los campos marcados en rojo');  // sin llamar al servidor
    p.mensaje('error-plato', '');
    try {
      const { mensaje } = await p.api.pedir('plato', {
        platoId: this.editando?.id ?? 0, nombre: f.texto('nombre'), descripcion: f.texto('descripcion'), categoria: f.campo('categoria').value,
        precio: Number(f.texto('precio')), vegetariano: f.campo('vegetariano').checked, sinGluten: f.campo('sinGluten').checked, locales,
      });
      this.dialogo.close();
      p.mensaje('aviso-platos', mensaje, true);
      await p.cargarPlatos();
    } catch (err) {
      p.mensaje('error-plato', err.message);
    }
  }
}

class PantallaAdmin extends PantallaConSesion {
  constructor() {
    super('exportar');
    this.porId('entrenar').onclick = () => this.entrenar();
    this.porId('excel').onclick = () => this.exportar('excel');
    this.porId('pdf').onclick = () => this.exportar('pdf');
    this.dialogoPlato = new DialogoPlato(this);
    this.cargarPlatos();
  }

  async entrenar() {
    try {
      const { entrenamiento: e } = await this.api.pedir('entrenar', {});
      this.mensaje('resultado', e.entrenado
        ? `Modelo entrenado con ${e.ejemplos} valoraciones. Error: ${e.errorAntes.toFixed(3)} → ${e.errorDespues.toFixed(3)}`
        : `Hay ${e.ejemplos} valoraciones; se necesitan al menos 5 para entrenar.`, e.entrenado);
    } catch (err) {
      this.mensaje('resultado', err.message);
    }
  }

  // El servidor entrega las filas (solo al Administrador) y el navegador arma el archivo.
  async exportar(formato) {
    await this.intentar(async () => {
      const reporte = new Reporte(await this.api.pedir('exportar&tipo=' + this.porId('tipo').value));
      formato === 'excel' ? reporte.descargarExcel() : reporte.imprimir();
    });
  }

  // ---------------------------------------------------------------- platos del menu
  async cargarPlatos() {
    this.mensaje('error-platos', '');
    try {
      const { platos, categorias, locales } = await this.api.pedir('platos');
      this.locales = locales;
      this.dialogoPlato.llenar(categorias, locales);
      this.porId('resumen-platos').textContent = `${platos.filter((p) => p.disponible).length} de ${platos.length} platos en la carta`;
      this.porId('platos-cuerpo').replaceChildren(...platos.map((p) => this.filaPlato(p)));
    } catch (err) {
      this.mensaje('error-platos', err.message);
    }
  }

  filaPlato(p) {
    const editar = el('button', { class: 'boton chico', type: 'button', texto: 'Editar', 'aria-label': 'Editar ' + p.nombre });
    editar.onclick = () => this.dialogoPlato.abrir(p);
    const accion = p.disponible ? 'Dar de baja' : 'Volver a ofrecer';
    const estado = el('button', { class: 'boton chico' + (p.disponible ? ' peligro' : ''), type: 'button', texto: accion, 'aria-label': `${accion} ${p.nombre}` });
    estado.onclick = () => this.cambiarEstado(p);
    return el('tr', p.disponible ? {} : { class: 'inactivo' },
      el('td', {}, p.nombre, el('small', { texto: p.categoria })),
      el('td', { texto: pesos(p.precio) }),
      el('td', { texto: this.locales.filter((l) => p.locales.includes(l.id)).map((l) => l.nombre).join(', ') || '—' }),
      el('td', {}, el('span', { class: 'etiqueta' + (p.disponible ? '' : ' gris'), texto: p.disponible ? 'En la carta' : 'De baja' }),
        el('small', { texto: p.validado ? 'Validado por Cocina' : 'Falta que Cocina lo valide' })),
      el('td', { class: 'derecha' }, editar, ' ', estado));
  }

  async cambiarEstado(p) {
    if (p.disponible && !confirm(`¿Dar de baja «${p.nombre}»? Dejará de aparecer en la carta y en los pedidos nuevos. Los pedidos ya creados se mantienen.`)) return;
    try {
      await this.api.pedir('plato-estado', { platoId: p.id, disponible: !p.disponible });
      this.mensaje('aviso-platos', p.disponible ? 'El plato fue dado de baja' : 'El plato vuelve a estar en la carta', true);
      await this.cargarPlatos();
    } catch (err) {
      this.mensaje('error-platos', err.message);
    }
  }
}

new PantallaAdmin();
