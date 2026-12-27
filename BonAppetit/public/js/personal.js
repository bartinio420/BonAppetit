// Administracion de personal: funcionarios, solicitudes de cambio y auditoria.
// Los permisos los decide el Cargo del usuario en el servidor (PHP); aqui solo se esconde lo que no corresponde mostrar.
const opciones = (valores, primera) => [
  el('option', { value: '', texto: primera }),
  ...valores.map((v) => el('option', { value: v, texto: v })),
];

// Dialogo "Nuevo funcionario".
class DialogoFuncionario {
  constructor(pantalla) {
    this.pantalla = pantalla;
    this.dialogo = pantalla.porId('dlg-nuevo');
    this.descripcion = pantalla.porId('descripcion-cargo');
    this.formulario = new Formulario('form-nuevo', () => this.registrar());
    this.formulario.campo('cargo').onchange = () => this.describirCargo();
    pantalla.porId('abrir-nuevo').onclick = () => this.abrir();
  }

  // Los cargos y generos que acepta el servidor.
  llenar(cargos, generos) {
    this.cargos = cargos;
    this.formulario.campo('genero').replaceChildren(...opciones(generos, 'Seleccionar'));
    this.formulario.campo('cargo').replaceChildren(...opciones(cargos.map((c) => c.nombre), 'Seleccionar'));
  }

  abrir() {
    this.formulario.limpiar();
    this.pantalla.mensaje('error-nuevo', '');
    this.descripcion.hidden = true;
    this.formulario.campo('nacimiento').max = new Date().toISOString().slice(0, 10);
    this.dialogo.showModal();
    this.formulario.campo('nombres').focus();
  }

  describirCargo() {
    const c = this.cargos.find((x) => x.nombre === this.formulario.campo('cargo').value);
    this.descripcion.hidden = !c;
    if (c) this.descripcion.textContent = `${c.nombre} tendrá acceso a: ${c.descripcion}`;
  }

  async registrar() {
    const p = this.pantalla;
    const bien = this.formulario.validar({
      nombres: Validador.obligatorio((v) => Validador.nombre(v, 60), 'Ingrese los nombres (2 a 60 caracteres)'),
      apellidos: Validador.obligatorio((v) => Validador.nombre(v, 60), 'Ingrese los apellidos (2 a 60 caracteres)'),
      rut: Validador.obligatorio(Validador.rut, 'RUT no válido'),
      nacimiento: Validador.obligatorio(Validador.fechaNacimiento, 'Debe ser mayor de 18 años'),
      telefono: Validador.obligatorio(Validador.telefono, 'Teléfono no válido'),
      correo: Validador.obligatorio(Validador.correo, 'Correo no válido'),
      emergencia: Validador.obligatorio((v) => v.length <= 120, 'Máximo 120 caracteres'),
      genero: Validador.obligatorio(),
      cargo: Validador.obligatorio(),
      clave: (v) => (v === '' ? 'Campo obligatorio' : Validador.clave(v) || 'Mínimo 8 caracteres, con letras y números'),
    });
    if (!bien) return p.mensaje('error-nuevo', 'Debe rellenar todos los campos obligatorios');  // sin llamar al servidor
    p.mensaje('error-nuevo', '');
    try {
      const { mensaje } = await p.api.pedir('personal', this.formulario.datos());
      this.dialogo.close();
      p.avisar(mensaje);
      await p.intentar(() => p.cargar());
    } catch (err) {
      p.mensaje('error-nuevo', err.message);
    }
  }
}

// Dialogo "Solicitar cambio de mis datos".
class DialogoSolicitud {
  constructor(pantalla) {
    this.pantalla = pantalla;
    this.dialogo = pantalla.porId('dlg-solicitud');
    this.formulario = new Formulario('form-solicitud', () => this.enviar());
    this.formulario.campo('campo').onchange = () => this.dibujarValorNuevo();
    pantalla.porId('abrir-solicitud').onclick = () => this.abrir();
  }

  llenar(generos) { this.generos = generos; }

  abrir() {
    this.formulario.limpiar();
    this.dibujarValorNuevo();
    this.pantalla.mensaje('error-solicitud', '');
    this.dialogo.showModal();
  }

  // El valor nuevo se escribe, salvo el genero, que se elige de la lista.
  dibujarValorNuevo() {
    const campo = this.formulario.campo('campo').value;
    const entrada = campo === 'genero'
      ? el('select', { name: 'nuevo' }, ...opciones(this.generos, 'Seleccionar'))
      : el('input', { type: 'text', name: 'nuevo', autocomplete: 'off', maxlength: '60', ...(campo === 'rut' ? { placeholder: '12.345.678-5' } : {}) });
    this.pantalla.porId('caja-nuevo').replaceChildren(
      el('label', { class: 'campo' }, 'Valor nuevo', entrada, el('span', { class: 'msg', texto: 'Dato no válido' })));
  }

  async enviar() {
    const p = this.pantalla, f = this.formulario;
    const campo = f.campo('campo').value;
    const regla = { rut: Validador.rut, genero: () => true }[campo] || ((v) => Validador.nombre(v, 60));
    const bien = f.validar({
      nuevo: Validador.obligatorio(regla, 'Dato no válido'),
      motivo: Validador.obligatorio((v) => v.length >= 3 && v.length <= 200, 'Indique el motivo (3 a 200 caracteres)'),
    });
    if (!bien) return p.mensaje('error-solicitud', 'Debe rellenar todos los campos obligatorios');
    p.mensaje('error-solicitud', '');
    try {
      const { mensaje } = await p.api.pedir('solicitud', { campo, nuevo: f.texto('nuevo'), motivo: f.texto('motivo') });
      this.dialogo.close();
      p.avisar(mensaje);
      if (p.yo.puedeGestionar) await p.intentar(() => p.cargar());
    } catch (err) {
      p.mensaje('error-solicitud', err.message);
    }
  }
}

class PantallaPersonal extends PantallaConSesion {
  static CAMPOS = { nombres: 'nombres', apellidos: 'apellidos', genero: 'género', rut: 'RUT' };

  constructor() {
    super('personal');
    this.funcionarios = [];
    this.solicitudes = [];
    this.dialogoFuncionario = new DialogoFuncionario(this);
    this.dialogoSolicitud = new DialogoSolicitud(this);
    this.porId('pestanas').onclick = (e) => {
      const b = e.target.closest('[data-vista]');
      if (b) this.mostrar(b.dataset.vista);
    };
    ['q', 'f-cargo', 'f-estado'].forEach((id) => this.porId(id).addEventListener('input', () => this.dibujarFuncionarios()));
    this.porId('filtros').onsubmit = (e) => e.preventDefault();
    document.querySelectorAll('[data-cerrar]').forEach((b) => (b.onclick = () => b.closest('dialog').close()));
    this.intentar(() => this.iniciar());
  }

  async iniciar() {
    const { usuario, ficha, cargos, generos } = await this.api.pedir('yo');
    this.yo = usuario;
    this.porId('f-cargo').replaceChildren(...opciones(cargos.map((c) => c.nombre), 'Todos los cargos'));
    this.dialogoFuncionario.llenar(cargos, generos);
    this.dialogoSolicitud.llenar(generos);
    if (!this.yo.puedeGestionar) {
      this.porId('titulo').textContent = 'Mis datos';
      this.porId('resumen').textContent = 'Si hay un error en su nombre, apellidos, género o RUT, puede solicitar el cambio.';
      this.dibujarFicha('mi-ficha', ficha);
      this.porId('v-mios').hidden = false;
      return;
    }
    this.porId('abrir-nuevo').hidden = false;
    this.porId('pestanas').hidden = false;
    this.porId('pestana-log').hidden = !this.yo.puedeAuditar;
    await this.cargar();
    this.mostrar('staff');
  }

  async cargar() {
    const [{ funcionarios }, { solicitudes }] = await Promise.all([this.api.pedir('personal'), this.api.pedir('solicitudes')]);
    this.funcionarios = funcionarios;
    this.solicitudes = solicitudes;
    this.dibujarFuncionarios();
    this.dibujarSolicitudes();
  }

  mostrar(vista) {
    for (const b of this.porId('pestanas').children) b.classList.toggle('activo', b.dataset.vista === vista);
    for (const v of ['staff', 'req', 'log']) this.porId('v-' + v).hidden = v !== vista;
    if (vista === 'log') this.intentar(() => this.cargarAuditoria());
  }

  // ---------------------------------------------------------------- funcionarios
  dibujarFuncionarios() {
    const q = this.porId('q').value.toLowerCase().trim(), cargo = this.porId('f-cargo').value, estado = this.porId('f-estado').value;
    const lista = this.funcionarios.filter((f) =>
      (!q || `${f.nombres} ${f.apellidos} ${f.rut} ${f.correo}`.toLowerCase().includes(q)) &&
      (!cargo || f.cargo === cargo) && (!estado || String(+f.activo) === estado));
    this.porId('resumen').textContent = `${this.funcionarios.filter((f) => f.activo).length} activos de ${this.funcionarios.length} funcionarios`;
    this.porId('tb').replaceChildren(...(lista.length ? lista.map((f) => this.filaFuncionario(f))
      : [el('tr', {}, el('td', { colspan: '6', class: 'vacio', texto: 'Ningún funcionario coincide con la búsqueda. Prueba con otro nombre o RUT.' }))]));
  }

  filaFuncionario(f) {
    const boton = el('button', { class: 'boton chico ' + (f.activo ? 'peligro' : ''), type: 'button', texto: f.activo ? 'Desactivar' : 'Reactivar' });
    boton.onclick = () => this.cambiarEstado(f);
    const ver = el('button', { class: 'boton chico', type: 'button', texto: 'Ver datos', 'aria-label': `Ver los datos de ${f.nombres} ${f.apellidos}` });
    ver.onclick = () => this.verFicha(f);
    return el('tr', f.activo ? {} : { class: 'inactivo' },
      el('td', {}, el('div', { class: 'quien' },
        el('div', { class: 'avatar', 'aria-hidden': 'true', texto: (f.nombres[0] + f.apellidos[0]).toUpperCase() }),
        el('div', {}, `${f.nombres} ${f.apellidos}`, el('small', { texto: f.correo })))),
      el('td', { texto: f.rut }),
      el('td', {}, el('span', { class: 'etiqueta' + (f.cargo === 'Administrador' ? ' oscura' : ''), texto: f.cargo })),
      el('td', { texto: f.telefono }),
      el('td', {}, el('span', { class: 'etiqueta' + (f.activo ? '' : ' gris'), texto: f.activo ? 'Activo' : 'Inactivo' })),
      el('td', { class: 'derecha' }, ver, ' ', boton));
  }

  verFicha(f) {
    this.porId('t-ficha').textContent = `Datos de ${f.nombres} ${f.apellidos}`;
    this.dibujarFicha('ficha', f);
    this.porId('dlg-ficha').showModal();
  }

  // Todos los datos de la ficha, solo para leer: la usan el dialogo y "Mis datos".
  dibujarFicha(id, f) {
    const [anio, mes, dia] = f.nacimiento.split('-');
    const datos = {
      'Nombres': f.nombres, 'Apellidos': f.apellidos, 'RUT': f.rut, 'Fecha de nacimiento': `${dia}-${mes}-${anio}`, 'Género': f.genero,
      'Teléfono': f.telefono, 'Correo': f.correo, 'Contacto de emergencia': f.emergencia,
      'Cargo': f.cargo, 'Usuario para entrar': f.usuario, 'Estado': f.activo ? 'Activo' : 'Inactivo',
    };
    this.porId(id).replaceChildren(...Object.entries(datos).flatMap(([nombre, valor]) => [el('dt', { texto: nombre }), el('dd', { texto: valor || '—' })]));
  }

  async cambiarEstado(f) {
    if (f.activo && !confirm(`¿Desactivar la cuenta de ${f.nombres} ${f.apellidos}? No podrá entrar al sistema.`)) return;
    await this.intentar(async () => {
      await this.api.pedir('personal-estado', { funcionarioId: f.id, activo: !f.activo });
      this.avisar(f.activo ? 'Cuenta desactivada' : 'Cuenta reactivada');
      await this.cargar();
    });
  }

  // ---------------------------------------------------------------- solicitudes
  dibujarSolicitudes() {
    this.porId('n-req').textContent = this.solicitudes.length;
    this.porId('solicitudes').replaceChildren(...(this.solicitudes.length ? this.solicitudes.map((s) => this.tarjetaSolicitud(s))
      : [el('div', { class: 'panel vacio', texto: 'No hay solicitudes pendientes. Cuando un funcionario pida cambiar su nombre, apellidos, género o RUT, aparecerá aquí.' })]));
  }

  tarjetaSolicitud(s) {
    const rechazar = el('button', { class: 'boton chico', type: 'button', texto: 'Rechazar' });
    const aprobar = el('button', { class: 'boton chico primario', type: 'button', texto: 'Aprobar' });
    rechazar.onclick = () => this.resolver(s, false);
    aprobar.onclick = () => this.resolver(s, true);
    return el('div', { class: 'panel solicitud' },
      el('div', {},
        el('strong', { texto: s.funcionario }), ' ', el('span', { class: 'etiqueta', texto: s.cargo }),
        el('div', { class: 'cambio' }, `Cambio de ${PantallaPersonal.CAMPOS[s.campo] || s.campo}: `,
          el('span', { class: 'antes', texto: s.antes }), el('span', { class: 'nuevo', texto: s.nuevo })),
        el('small', { class: 'suave', texto: `Motivo: ${s.motivo} · Solicitado ${s.fecha}` })),
      el('div', { class: 'botones', style: 'margin:0' }, rechazar, aprobar));
  }

  async resolver(s, aprobar) {
    await this.intentar(async () => {
      await this.api.pedir('solicitud-resolver', { solicitudId: s.id, aprobar });
      this.avisar(aprobar ? 'Solicitud aprobada' : 'Solicitud rechazada');
      await this.cargar();
    });
  }

  // ---------------------------------------------------------------- auditoria
  async cargarAuditoria() {
    const { registros } = await this.api.pedir('auditoria');
    this.porId('lg').replaceChildren(...registros.map((r) => el('tr', {},
      el('td', { texto: r.fecha, style: 'white-space:nowrap;color:var(--gris)' }), el('td', { texto: r.usuario }), el('td', { texto: r.accion }))));
  }
}

new PantallaPersonal();
