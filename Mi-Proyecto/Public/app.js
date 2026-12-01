'use strict';

const formAlumno      = document.querySelector('#form-alumno');
const tbody           = document.querySelector('#cuerpo-tabla');
const btnActualizar   = document.querySelector('#btn-actualizar');
const apiResultado    = document.querySelector('#api-resultado');
const tablaEstado     = document.querySelector('#tabla-estado');
const tituloFormulario = document.querySelector('#titulo-formulario');
const btnSubmit       = document.querySelector('#btn-submit');

let modoEdicion       = false;
let usuarioEditando   = null;
let btnCancelar       = null;

async function cargarAlumnos() {
  try {
    const res = await fetch('/api/usuarios');
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    const lista = await res.json();
    renderizarTabla(lista);
    if (tablaEstado) tablaEstado.textContent = `${lista.length} usuario(s) cargado(s).`;
  } catch (err) {
    console.error(err);
    if (tablaEstado) tablaEstado.textContent = `Error al cargar: ${err.message}`;
  }
}

function renderizarTabla(lista) {
  if (!tbody) return;
  tbody.innerHTML = '';

  if (!lista || lista.length === 0) {
    const tr = document.createElement('tr');
    const td = document.createElement('td');
    td.colSpan = 4;
    td.className = 'vacio';
    td.textContent = 'Sin usuarios registrados';
    tr.appendChild(td);
    tbody.appendChild(tr);
    return;
  }

  lista.forEach((u) => {
    const tr = document.createElement('tr');
    tr.dataset.usuario = u.usuario;

    const tdUsu = document.createElement('td');
    tdUsu.textContent = u.usuario;

    const tdNom = document.createElement('td');
    tdNom.textContent = u.nombre;

    const tdRol = document.createElement('td');
    tdRol.textContent = u.rol;

    const tdAcciones = document.createElement('td');
    tdAcciones.className = 'acciones';

    const btnEditar = document.createElement('button');
    btnEditar.textContent = 'Editar';
    btnEditar.dataset.accion = 'editar';
    btnEditar.dataset.usuario = u.usuario;

    const btnEliminar = document.createElement('button');
    btnEliminar.textContent = 'Eliminar';
    btnEliminar.dataset.accion = 'eliminar';
    btnEliminar.dataset.usuario = u.usuario;

    tdAcciones.appendChild(btnEditar);
    tdAcciones.appendChild(btnEliminar);

    tr.appendChild(tdUsu);
    tr.appendChild(tdNom);
    tr.appendChild(tdRol);
    tr.appendChild(tdAcciones);
    tbody.appendChild(tr);
  });
}

if (tbody) {
  tbody.addEventListener('click', (e) => {
    const boton = e.target.closest('button[data-accion]');
    if (!boton) return;

    const usuario = boton.dataset.usuario;
    const accion = boton.dataset.accion;

    if (accion === 'editar') editarAlumno(usuario);
    if (accion === 'eliminar') eliminarAlumno(usuario);
  });
}

function editarAlumno(usuario) {
  if (!tbody) return;

  const fila = [...tbody.querySelectorAll('tr')].find(
    (tr) => tr.children[0]?.textContent === usuario
  );
  if (!fila) return;

  document.querySelector('#nombre').value = fila.children[1].textContent;
  document.querySelector('#usuario').value = usuario;
  document.querySelector('#rol').value = fila.children[2].textContent;
  document.querySelector('#contrasena').value = '';

  modoEdicion = true;
  usuarioEditando = usuario;

  if (tituloFormulario) tituloFormulario.textContent = 'Editar usuario';
  if (btnSubmit) btnSubmit.textContent = 'Guardar cambios';

  const userInput = document.querySelector('#usuario');
  if (userInput) userInput.readOnly = true;

  mostrarBotonCancelar(true);

  if (apiResultado) {
    apiResultado.textContent = `Editando usuario ${usuario}...`;
    apiResultado.classList.remove('error');
  }
}

function salirModoEdicion() {
  modoEdicion = false;
  usuarioEditando = null;

  const userInput = document.querySelector('#usuario');
  if (userInput) userInput.readOnly = false;

  if (tituloFormulario) tituloFormulario.textContent = 'Registrar usuario';
  if (btnSubmit) btnSubmit.textContent = 'Registrar';

  mostrarBotonCancelar(false);
}

function mostrarBotonCancelar(visible) {
  if (!formAlumno) return;

  if (!btnCancelar) {
    btnCancelar = document.querySelector('#btn-cancelar-edicion');

    if (!btnCancelar) {
      btnCancelar = document.createElement('button');
      btnCancelar.type = 'button';
      btnCancelar.id = 'btn-cancelar-edicion';
      btnCancelar.textContent = 'Cancelar';
      btnCancelar.style.marginLeft = '0.5rem';

      const submitBtn = formAlumno.querySelector('button[type="submit"]');
      if (submitBtn) {
        submitBtn.insertAdjacentElement('afterend', btnCancelar);
      } else {
        formAlumno.appendChild(btnCancelar);
      }

      btnCancelar.addEventListener('click', () => {
        formAlumno.reset();
        salirModoEdicion();
        if (tablaEstado) tablaEstado.textContent = 'Edición cancelada.';
      });
    }
  }

  btnCancelar.style.display = visible ? 'inline-block' : 'none';
}

if (formAlumno) {
  formAlumno.addEventListener('submit', async (e) => {
    e.preventDefault();

    const datos = {
      nombre: document.querySelector('#nombre').value.trim(),
      usuario: document.querySelector('#usuario').value.trim(),
      contrasena: document.querySelector('#contrasena').value.trim(),
      rol: document.querySelector('#rol').value.trim(),
    };

    if (!datos.nombre || !datos.usuario || !datos.contrasena || !datos.rol) {
      if (apiResultado) {
        apiResultado.textContent = 'Completa todos los campos.';
        apiResultado.classList.add('error');
      }
      return;
    }

    const url = modoEdicion
      ? `/api/usuarios/${encodeURIComponent(usuarioEditando)}`
      : '/api/usuarios';
    const method = modoEdicion ? 'PUT' : 'POST';

    try {
      const res = await fetch(url, {
        method,
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(datos),
      });

      if (!res.ok) throw new Error(`HTTP ${res.status}`);

      if (apiResultado) {
        apiResultado.textContent = `Servidor respondió: ${await res.text()}`;
        apiResultado.classList.remove('error');
      }

      salirModoEdicion();
      formAlumno.reset();
      await cargarAlumnos();
    } catch (err) {
      if (apiResultado) {
        apiResultado.textContent = `Error: ${err.message}`;
        apiResultado.classList.add('error');
      }
    }
  });
}

async function eliminarAlumno(usuario) {
  if (!confirm(`¿Eliminar al usuario ${usuario}?`)) return;

  try {
    const res = await fetch(`/api/usuarios/${encodeURIComponent(usuario)}`, {
      method: 'DELETE',
    });
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    await cargarAlumnos();
    if (tablaEstado) tablaEstado.textContent = 'Usuario eliminado correctamente.';
  } catch (err) {
    console.error(err);
    if (tablaEstado) tablaEstado.textContent = `Error al eliminar: ${err.message}`;
  }
}

if (btnActualizar) {
  btnActualizar.addEventListener('click', cargarAlumnos);
}

if (tbody) {
  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', cargarAlumnos);
  } else {
    cargarAlumnos();
  }
}