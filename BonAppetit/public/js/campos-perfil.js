// Parte del formulario que comparten "Crear cuenta" y "Mi perfil": alergias y preferencias de comida.
// Se dibuja dentro de <div id="campos-perfil"> y deja los datos en form.elements.
async function dibujarCamposPerfil(form) {
  const { alergenos } = await api('alergenos');
  const caja = document.getElementById('campos-perfil');

  const grupoAlergias = el('fieldset', { class: 'campo-grupo', id: 'grupo-alergias' }, el('legend', { texto: 'Alergias' }));
  const rejilla = el('div', { class: 'rejilla-checks' });
  for (const a of alergenos) {
    rejilla.append(el('label', { class: 'check' },
      el('input', { type: 'checkbox', name: 'alergias', value: a.id }), el('span', { texto: a.nombre })));
  }
  const ninguna = el('input', { type: 'checkbox', name: 'sinAlergias' });
  grupoAlergias.append(rejilla, el('label', { class: 'check' }, ninguna, el('span', { texto: 'No tengo alergias' })),
    el('span', { class: 'msg', texto: 'Marque sus alergias o la opción "No tengo alergias"' }));

  // "No tengo alergias" y las alergias concretas se excluyen entre si.
  const checks = () => [...rejilla.querySelectorAll('input')];
  ninguna.onchange = () => { if (ninguna.checked) checks().forEach((c) => (c.checked = false)); };
  rejilla.onchange = () => { if (checks().some((c) => c.checked)) ninguna.checked = false; };

  const preferencias = el('fieldset', { class: 'campo-grupo' }, el('legend', { texto: 'Preferencias de comida' }),
    el('label', { class: 'check' }, el('input', { type: 'checkbox', name: 'vegetariano' }), el('span', { texto: 'Vegetariano' })),
    el('label', { class: 'check' }, el('input', { type: 'checkbox', name: 'sinGluten' }), el('span', { texto: 'Sin gluten' })),
    el('label', { class: 'campo' }, 'Picante máximo',
      el('select', { name: 'picanteMaximo' }, ...['Nada', 'Suave', 'Medio', 'Muy picante'].map((t, i) =>
        el('option', { value: i, texto: t, ...(i === 3 ? { selected: '' } : {}) })))),
    el('label', { class: 'campo' }, 'Presupuesto máximo por plato (0 = sin límite)',
      el('input', { type: 'number', name: 'presupuesto', min: 0, max: 1000000, step: 500, value: 0 })));

  caja.replaceChildren(grupoAlergias, preferencias);
}

// Pone en el formulario lo que ya hay guardado en el perfil.
function llenarCamposPerfil(form, perfil) {
  form.querySelectorAll('input[name="alergias"]').forEach((c) => (c.checked = perfil.alergias.includes(Number(c.value))));
  form.elements.sinAlergias.checked = perfil.alergias.length === 0;
  form.elements.vegetariano.checked = !!Number(perfil.preferencias.vegetariano);
  form.elements.sinGluten.checked = !!Number(perfil.preferencias.sin_gluten);
  form.elements.picanteMaximo.value = perfil.preferencias.picante_maximo;
  form.elements.presupuesto.value = perfil.preferencias.presupuesto;
}

function leerCamposPerfil(form) {
  return {
    alergias: [...form.querySelectorAll('input[name="alergias"]:checked')].map((c) => Number(c.value)),
    sinAlergias: form.elements.sinAlergias.checked,
    vegetariano: form.elements.vegetariano.checked,
    sinGluten: form.elements.sinGluten.checked,
    picanteMaximo: Number(form.elements.picanteMaximo.value),
    presupuesto: Number(form.elements.presupuesto.value) || 0,
  };
}

// Obliga a elegir alergias o "No tengo alergias" (RQF04, escenario 4).
function validarAlergias(form) {
  const d = leerCamposPerfil(form);
  return marcar(document.getElementById('grupo-alergias'), d.alergias.length > 0 || d.sinAlergias);
}
