// Login: el servidor valida usuario y clave contra MySQL y responde a que pantalla ir segun el rol.

document.querySelector("#form-login").addEventListener("submit", async (evento) => {
  evento.preventDefault();
  const f = evento.target;
  const error = document.querySelector("#error-login");
  error.hidden = true;
  try {
    const respuesta = await fetch("/api/login", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ usuario: f.usuario.value.trim(), clave: f.clave.value }),
    });
    const cuerpo = await respuesta.json().catch(() => ({}));
    if (!respuesta.ok) throw new Error(cuerpo.error || "No se pudo iniciar sesión");
    location.href = cuerpo.redirigir;
  } catch (e) {
    error.textContent = e.message === "Failed to fetch" ? "No hay conexión con el servidor" : e.message;
    error.hidden = false;
  }
});
