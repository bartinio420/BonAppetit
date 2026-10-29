barraLateral([['recomendador.html', 'Recomendador'], ['calificar.html', 'Calificar platos'], ['perfil.html', 'Mi perfil']]);
const contenedor = document.getElementById('platos');

function tarjeta(p) {
  const nota = el('select', { name: 'calificacion' }, el('option', { value: '', texto: 'Sin calificar' }),
    ...[1, 2, 3, 4, 5].map((n) => el('option', { value: n, texto: '★'.repeat(n) + ' ' + n })));
  const comentario = el('textarea', { name: 'comentario', maxlength: 500, placeholder: 'Comentario (opcional)' });
  nota.value = p.calificacion ?? '';
  comentario.value = p.comentario ?? '';
  const msg = el('span', { class: 'msg' });
  const guardar = el('button', { class: 'boton chico primario', type: 'submit', texto: 'Guardar opinión' });

  const form = el('form', { class: 'panel plato-valorar', novalidate: '' },
    el('header', {}, el('strong', { texto: p.nombre }), el('span', { class: 'etiqueta', texto: p.categoria })),
    el('div', { class: 'campo' }, nota, msg), el('div', { class: 'campo' }, comentario), guardar);

  form.addEventListener('submit', async (e) => {
    e.preventDefault();
    if (!marcar(nota, nota.value !== '', 'Elige una calificación')) return;
    try {
      await api('valorar', { platoId: p.id, calificacion: Number(nota.value), comentario: comentario.value });
      guardar.textContent = 'Guardado ✓';
    } catch (err) {
      marcar(nota, false, err.message);
    }
  });
  return form;
}

api('menu')
  .then(({ menu }) => contenedor.replaceChildren(...menu.map(tarjeta)))
  .catch((err) => mostrarError('error-cal', err.message));
