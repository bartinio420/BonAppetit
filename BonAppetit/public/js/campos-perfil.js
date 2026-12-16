// Parte del formulario que comparten "Crear cuenta" y "Mi perfil": alergias y preferencias de comida.
class CamposPerfil {
  constructor(formulario, api) {
    this.formulario = formulario;
    this.api = api;
  }

  // Se dibuja dentro de <div id="campos-perfil">; sus campos quedan en el formulario.
  async dibujar() {
    const { alergenos } = await this.api.pedir('alergenos');
    const rejilla = el('div', { class: 'rejilla-checks' }, ...alergenos.map((a) => this.casilla(a.nombre, { name: 'alergias', value: a.id })));
    const ninguna = this.casilla('No tengo alergias', { name: 'sinAlergias' });
    this.grupo = el('fieldset', { class: 'campo-grupo', id: 'grupo-alergias' }, el('legend', { texto: 'Alergias' }), rejilla, ninguna,
      el('span', { class: 'msg', texto: 'Marque sus alergias o la opción "No tengo alergias"' }));
    const preferencias = el('fieldset', { class: 'campo-grupo' }, el('legend', { texto: 'Preferencias de comida' }),
      this.casilla('Vegetariano', { name: 'vegetariano' }), this.casilla('Sin gluten', { name: 'sinGluten' }));
    document.getElementById('campos-perfil').replaceChildren(this.grupo, preferencias);

    // "No tengo alergias" y las alergias concretas se excluyen entre si.
    const marca = this.formulario.campo('sinAlergias');
    marca.onchange = () => { if (marca.checked) this.alergias().forEach((c) => (c.checked = false)); };
    rejilla.onchange = () => { if (this.alergias().some((c) => c.checked)) marca.checked = false; };
  }

  casilla(texto, atributos) {
    return el('label', { class: 'check' }, el('input', { type: 'checkbox', ...atributos }), el('span', { texto }));
  }

  alergias() { return [...this.formulario.form.querySelectorAll('input[name="alergias"]')]; }

  // Pone en el formulario lo que ya hay guardado en el perfil.
  llenar(perfil) {
    const f = this.formulario;
    this.alergias().forEach((c) => (c.checked = perfil.alergias.includes(Number(c.value))));
    f.campo('sinAlergias').checked = perfil.alergias.length === 0;
    f.campo('vegetariano').checked = !!perfil.preferencias.vegetariano;
    f.campo('sinGluten').checked = !!perfil.preferencias.sin_gluten;
  }

  leer() {
    const f = this.formulario;
    return {
      alergias: this.alergias().filter((c) => c.checked).map((c) => Number(c.value)),
      sinAlergias: f.campo('sinAlergias').checked,
      vegetariano: f.campo('vegetariano').checked,
      sinGluten: f.campo('sinGluten').checked,
    };
  }

  // Obliga a elegir alergias o "No tengo alergias" (RQF04, escenario 4).
  validar() {
    const d = this.leer();
    return this.formulario.marcar(this.grupo, d.alergias.length > 0 || d.sinAlergias);
  }
}
