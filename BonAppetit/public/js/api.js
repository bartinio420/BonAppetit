// Habla con api.php: es el unico objeto que llama al servidor. Siempre manda y recibe JSON.
class Api {
  // Sin datos es una consulta (GET); con datos, una accion (POST).
  async pedir(accion, datos) {
    const opciones = datos === undefined
      ? {}
      : { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(datos) };
    const r = await fetch('api.php?accion=' + accion, opciones);
    const cuerpo = await r.json().catch(() => ({ ok: false, error: 'Respuesta inválida del servidor' }));
    if (r.status === 401 && accion !== 'login') {  // sesion vencida o sin iniciar
      // Si la pagina hizo varias peticiones a la vez, vale el primer aviso: dice por que se cerro la sesion.
      if (!sessionStorage.getItem('aviso')) sessionStorage.setItem('aviso', cuerpo.error || 'Debe iniciar sesión');
      location.href = 'login.html';
    }
    if (!cuerpo.ok) throw new Error(cuerpo.error || 'Error desconocido');
    return cuerpo;
  }
}
