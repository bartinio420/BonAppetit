const form = document.getElementById('form-login');

const aviso = sessionStorage.getItem('aviso');  // p. ej. "Su sesión se cerró por inactividad"
if (aviso) { mostrarError('error-login', aviso); sessionStorage.removeItem('aviso'); }

form.addEventListener('submit', async (e) => {
  e.preventDefault();
  const usuario = form.usuario.value.trim(), clave = form.clave.value;
  form.querySelectorAll('.campo').forEach((c) => c.classList.toggle('error', false));
  if (!usuario || !clave) {
    [form.usuario, form.clave].forEach((c) => marcar(c, c.value.trim() !== ''));
    return mostrarError('error-login', 'Debe rellenar todos los campos');  // sin llamar al servidor
  }
  try {
    const { usuario: u } = await api('login', { usuario, clave });
    location.href = u.rol === 'Personal' ? 'admin.html' : 'recomendador.html';
  } catch (err) {
    mostrarError('error-login', err.message);
  }
});
