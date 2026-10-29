const form = document.getElementById('form-registro');
dibujarCamposPerfil(form).catch((err) => mostrarError('error-registro', err.message));

form.addEventListener('submit', async (e) => {
  e.preventDefault();
  mostrarError('error-registro', '');

  const vacio = (v) => v.trim() === '';
  const obligatorio = (regla, mensaje) => (v) => (vacio(v) ? 'Campo obligatorio' : regla(v) || mensaje);
  const bien = validarFormulario(form, {
    nombre: obligatorio(Validar.nombre, 'Ingrese su nombre (2 a 80 caracteres)'),
    rut: obligatorio(Validar.rut, 'RUT no válido'),
    correo: obligatorio(Validar.correo, 'Correo no válido'),
    clave: obligatorio(Validar.clave, 'Mínimo 8 caracteres, con letras y números'),
  });
  const alergiasBien = validarAlergias(form);
  const consentimientoBien = marcar(form.consentimiento, form.consentimiento.checked);
  if (!bien || !alergiasBien || !consentimientoBien) {
    return mostrarError('error-registro', 'Debe rellenar todos los campos obligatorios');  // sin llamar al servidor
  }

  try {
    const { mensaje } = await api('registro', {
      nombre: form.nombre.value.trim(),
      rut: form.rut.value.trim(),
      correo: form.correo.value.trim(),
      clave: form.clave.value,
      consentimiento: true,
      ...leerCamposPerfil(form),
    });
    mostrarError('error-registro', mensaje, true);
    setTimeout(() => (location.href = 'login.html'), 1200);
  } catch (err) {
    mostrarError('error-registro', err.message);
  }
});
