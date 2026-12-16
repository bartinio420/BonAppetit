// Administracion: reentrenar la IA, exportar los datos y ver los platos.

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

class PantallaAdmin extends PantallaConSesion {
  constructor() {
    super('exportar');
    this.porId('entrenar').onclick = () => this.entrenar();
    this.porId('excel').onclick = () => this.exportar('excel');
    this.porId('pdf').onclick = () => this.exportar('pdf');
    this.dibujarPlatos();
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

  // La tabla de platos usa los mismos datos que se exportan.
  async dibujarPlatos() {
    try {
      const { columnas, filas } = await this.api.pedir('exportar&tipo=platos');
      this.porId('platos-cab').replaceChildren(el('tr', {}, ...columnas.map((c) => el('th', { texto: c }))));
      this.porId('platos-cuerpo').replaceChildren(...filas.map((f) =>
        el('tr', {}, ...f.map((v, i) => el('td', { texto: columnas[i] === 'Precio' ? pesos(v) : v })))));
    } catch (err) {
      this.mensaje('error-platos', err.message);
    }
  }
}

new PantallaAdmin();
