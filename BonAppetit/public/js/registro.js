// Crear cuenta de cliente.
class PantallaRegistro extends Pantalla {
  constructor() {
    super('registro');
    this.formulario = new Formulario('form-registro', () => this.enviar());
    this.perfil = new CamposPerfil(this.formulario, this.api);
    this.intentar(() => this.perfil.dibujar());
  }

  async enviar() {
    const f = this.formulario;
    const bien = f.validar({
      nombre: Validador.obligatorio(Validador.nombre, 'Ingrese su nombre (2 a 80 caracteres)'),
      rut: Validador.obligatorio(Validador.rut, 'RUT no válido'),
      correo: Validador.obligatorio(Validador.correo, 'Correo no válido'),
      clave: (v) => (v === '' ? 'Campo obligatorio' : Validador.clave(v) || 'Mínimo 8 caracteres, con letras y números'),
    });
    const alergiasBien = this.perfil.validar();
    const consentimiento = f.campo('consentimiento');
    const consentimientoBien = f.marcar(consentimiento, consentimiento.checked);
    if (!bien || !alergiasBien || !consentimientoBien) {
      return this.error('Debe rellenar todos los campos obligatorios');  // sin llamar al servidor
    }
    await this.intentar(async () => {
      const { mensaje } = await this.api.pedir('registro', {
        nombre: f.texto('nombre'), rut: f.texto('rut'), correo: f.texto('correo'), clave: f.campo('clave').value,
        consentimiento: true, ...this.perfil.leer(),
      });
      this.mensaje('error-registro', mensaje, true);
      setTimeout(() => (location.href = 'login.html'), 1200);
    });
  }
}

new PantallaRegistro();
