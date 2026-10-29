barraLateral([['recomendador.html', 'Recomendador'], ['calificar.html', 'Calificar platos'], ['perfil.html', 'Mi perfil']]);
const form = document.getElementById('form-perfil');

(async () => {
  try {
    const [{ perfil }] = await Promise.all([api('perfil'), dibujarCamposPerfil(form)]);
    document.getElementById('datos-usuario').textContent = `${perfil.nombre} · ${perfil.rut}`;
    llenarCamposPerfil(form, perfil);
  } catch (err) {
    mostrarError('error-perfil', err.message);
  }
})();

form.addEventListener('submit', async (e) => {
  e.preventDefault();
  mostrarError('error-perfil', '');
  if (!validarAlergias(form)) return mostrarError('error-perfil', 'Marque sus alergias o la opción "No tengo alergias"');
  try {
    const { mensaje } = await api('perfil', leerCamposPerfil(form));
    mostrarError('error-perfil', mensaje, true);
  } catch (err) {
    mostrarError('error-perfil', err.message);
  }
});
