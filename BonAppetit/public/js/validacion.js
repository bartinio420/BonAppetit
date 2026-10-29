// Validacion de formularios en el navegador. Son las mismas reglas que php/Validador.php:
// aqui solo sirven para avisar rapido; el servidor vuelve a validar todo.
const Validar = {
  rut(texto) {
    if (!/^\d{1,2}\.?\d{3}\.?\d{3}-[\dkK]$/.test(texto)) return false;
    const [cuerpo, dv] = texto.replace(/\./g, '').split('-');
    let suma = 0, factor = 2;
    for (let i = cuerpo.length - 1; i >= 0; i--) {
      suma += Number(cuerpo[i]) * factor;
      factor = factor === 7 ? 2 : factor + 1;
    }
    const esperado = 11 - (suma % 11);
    return dv.toUpperCase() === (esperado === 11 ? '0' : esperado === 10 ? 'K' : String(esperado));
  },
  correo: (texto) => texto.length <= 120 && /^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(texto),
  clave: (texto) => texto.length >= 8 && /[A-Za-z]/.test(texto) && /\d/.test(texto),
  nombre: (texto) => texto.trim().length >= 2 && texto.trim().length <= 80,
};

// Marca un campo (o grupo) en rojo y muestra su mensaje. Devuelve true si el campo esta bien.
function marcar(elemento, ok, mensaje) {
  const caja = elemento.closest('.campo, .campo-grupo');
  caja.classList.toggle('error', !ok);
  const msg = caja.querySelector('.msg');
  if (msg && mensaje) msg.textContent = mensaje;
  return ok;
}

// reglas: { nombreDelCampo: (valor) => true | "mensaje de error" }. Devuelve true si todo esta bien.
function validarFormulario(form, reglas) {
  let todoBien = true;
  for (const [nombre, regla] of Object.entries(reglas)) {
    const campo = form.elements[nombre];
    const resultado = regla(campo.value);
    const ok = resultado === true;
    marcar(campo, ok, ok ? '' : resultado);
    if (!ok) todoBien = false;
  }
  return todoBien;
}
