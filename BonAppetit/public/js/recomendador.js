barraLateral([['recomendador.html', 'Recomendador'], ['calificar.html', 'Calificar platos'], ['perfil.html', 'Mi perfil']]);
const form = document.getElementById('form-filtros');
const lista = document.getElementById('lista');

async function recomendar() {
  mostrarError('error-reco', '');
  try {
    const { recomendaciones } = await api('recomendar', { categoria: form.categoria.value });
    lista.replaceChildren();
    if (!recomendaciones.length) {
      lista.append(el('p', { class: 'vacio', texto: 'No hay platos que cumplan con tu perfil. Revisa tus preferencias o prueba otro tipo de plato.' }));
    }
    recomendaciones.forEach((r, i) => {
      lista.append(el('article', { class: 'recomendado' + (i === 0 ? ' primero' : '') },
        el('span', { class: 'etiqueta', texto: r.categoria }),
        el('h3', { texto: r.nombre }),
        el('p', { texto: r.descripcion }),
        el('span', { class: 'precio', texto: pesos(r.precio) }),
        ...r.motivos.map((m) => el('span', { class: 'etiqueta gris', texto: m })),
        el('p', { class: 'puntaje', texto: `Afinidad ${r.puntaje}%` })));
    });
  } catch (err) {
    mostrarError('error-reco', err.message);
  }
}

form.addEventListener('submit', (e) => { e.preventDefault(); recomendar(); });
recomendar();
