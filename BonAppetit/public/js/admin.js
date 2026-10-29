barraLateral([['admin.html', 'Modelo de IA']]);

document.getElementById('entrenar').addEventListener('click', async () => {
  try {
    const { entrenamiento: e } = await api('entrenar', {});
    mostrarError('resultado', e.entrenado
      ? `Modelo entrenado con ${e.ejemplos} valoraciones. Error: ${e.errorAntes.toFixed(3)} → ${e.errorDespues.toFixed(3)}`
      : `Hay ${e.ejemplos} valoraciones; se necesitan al menos 5 para entrenar.`, e.entrenado);
  } catch (err) {
    mostrarError('resultado', err.message);
  }
});
