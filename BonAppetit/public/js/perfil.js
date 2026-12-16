// Mi perfil: alergias y preferencias del cliente.
class PantallaPerfil extends PantallaConSesion {
  constructor() {
    super('perfil');
    this.formulario = new Formulario('form-perfil', () => this.guardar());
    this.campos = new CamposPerfil(this.formulario, this.api);
    this.intentar(() => this.cargar());
  }

  async cargar() {
    const [{ perfil }] = await Promise.all([this.api.pedir('perfil'), this.campos.dibujar()]);
    this.porId('datos-usuario').textContent = `${perfil.nombre} · ${perfil.rut}`;
    this.campos.llenar(perfil);
  }

  async guardar() {
    if (!this.campos.validar()) return this.error('Marque sus alergias o la opción "No tengo alergias"');
    await this.intentar(async () => {
      const { mensaje } = await this.api.pedir('perfil', this.campos.leer());
      this.mensaje('error-perfil', mensaje, true);
    });
  }
}

new PantallaPerfil();
