// Inicio de sesion.
class PantallaLogin extends Pantalla {
  constructor() {
    super('login');
    this.formulario = new Formulario('form-login', () => this.enviar());
    const aviso = sessionStorage.getItem('aviso');  // p. ej. "Su sesión se cerró por inactividad"
    if (aviso) { this.error(aviso); sessionStorage.removeItem('aviso'); }
  }

  async enviar() {
    const obligatorio = Validador.obligatorio();
    if (!this.formulario.validar({ usuario: obligatorio, clave: obligatorio })) {
      return this.error('Debe rellenar todos los campos');  // sin llamar al servidor
    }
    await this.intentar(async () => {
      const { usuario } = await this.api.pedir('login', { usuario: this.formulario.texto('usuario'), clave: this.formulario.campo('clave').value });
      location.href = usuario.pagina;  // la pagina de inicio la decide cada tipo de usuario en el servidor
    });
  }
}

new PantallaLogin();
