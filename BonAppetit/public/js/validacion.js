// Validacion de formularios en el navegador. Son las mismas reglas que php/Validador.php:
// aqui solo sirven para avisar rapido; el servidor vuelve a validar todo.
class Validador {
  static rut(texto) {
    if (!/^\d{1,2}\.?\d{3}\.?\d{3}-[\dkK]$/.test(texto)) return false;
    const [cuerpo, dv] = texto.replace(/\./g, '').split('-');
    let suma = 0, factor = 2;
    for (let i = cuerpo.length - 1; i >= 0; i--) {
      suma += Number(cuerpo[i]) * factor;
      factor = factor === 7 ? 2 : factor + 1;
    }
    const esperado = 11 - (suma % 11);
    return dv.toUpperCase() === (esperado === 11 ? '0' : esperado === 10 ? 'K' : String(esperado));
  }

  static correo(texto) { return texto.length <= 120 && /^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(texto); }
  static clave(texto) { return texto.length >= 8 && /[A-Za-z]/.test(texto) && /\d/.test(texto); }
  static nombre(texto, maximo = 80) { return texto.trim().length >= 2 && texto.trim().length <= maximo; }

  // Entre 9 y 11 digitos (ej. +56 9 1234 5678); los espacios y el + son opcionales.
  static telefono(texto) {
    const digitos = texto.replace(/\D/g, '').length;
    return /^\+?[\d\s]+$/.test(texto) && digitos >= 9 && digitos <= 11;
  }

  // AAAA-MM-DD real, no futura y de una persona de al menos 18 anios.
  static fechaNacimiento(texto) {
    if (!/^\d{4}-\d{2}-\d{2}$/.test(texto)) return false;
    const [a, m, dia] = texto.split('-').map(Number);
    const d = new Date(a, m - 1, dia);
    if (d.getFullYear() !== a || d.getMonth() !== m - 1 || d.getDate() !== dia) return false;  // rechaza 31 de febrero
    const hoy = new Date();
    let edad = hoy.getFullYear() - d.getFullYear();
    if (hoy < new Date(hoy.getFullYear(), d.getMonth(), d.getDate())) edad--;
    return edad >= 18 && edad <= 100;
  }

  // Regla para Formulario.validar: el campo no puede estar vacio y ademas debe cumplir la regla.
  static obligatorio(regla = () => true, mensaje = '') {
    return (v) => (v.trim() === '' ? 'Campo obligatorio' : regla(v.trim()) || mensaje);
  }
}

// Un <form> de la pagina: avisa cuando se envia, lee sus campos y marca en rojo los que estan mal.
class Formulario {
  constructor(id, alEnviar) {
    this.form = document.getElementById(id);
    this.form.addEventListener('submit', (e) => { e.preventDefault(); alEnviar(); });
  }

  campo(nombre) { return this.form.elements[nombre]; }
  texto(nombre) { return this.campo(nombre).value.trim(); }
  datos() { return Object.fromEntries(new FormData(this.form)); }

  limpiar() {
    this.form.reset();
    this.form.querySelectorAll('.campo, .campo-grupo').forEach((c) => c.classList.remove('error'));
  }

  // Marca un campo (o grupo) en rojo y muestra su mensaje. Devuelve true si el campo esta bien.
  marcar(elemento, ok, mensaje) {
    const caja = elemento.closest('.campo, .campo-grupo');
    caja.classList.toggle('error', !ok);
    const msg = caja.querySelector('.msg');
    if (msg && mensaje) msg.textContent = mensaje;
    return ok;
  }

  // reglas: { nombreDelCampo: (valor) => true | "mensaje de error" }. Devuelve true si todo esta bien.
  validar(reglas) {
    let todoBien = true;
    for (const [nombre, regla] of Object.entries(reglas)) {
      const campo = this.campo(nombre);
      const resultado = regla(campo.value);
      if (!this.marcar(campo, resultado === true, resultado === true ? '' : resultado)) todoBien = false;
    }
    return todoBien;
  }
}
