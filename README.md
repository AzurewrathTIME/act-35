# 🎓 Sistema CRUD con SQLite y POO - C++ & Web

¡Bienvenido al sistema de administración de usuarios! Este proyecto implementa un **CRUD completo** con un frontend en **HTML, CSS y JavaScript**, y un backend en **C++** utilizando **Programación Orientada a Objetos (POO)** y una base de datos relacional **SQLite**.

Este repositorio corresponde a la **Actividad 35: Composición**, donde se formaliza y documenta la relación entre las clases, demostrando la aplicación del **Principio de Responsabilidad Única (SRP)** y el uso de **Composición** en lugar de **Herencia**.

---

## 🏗️ Arquitectura del Servidor (SRP y Composición)

El diseño del backend está dividido en tres clases principales, cada una con una única responsabilidad:

1. **`Servidor`**: Su única responsabilidad es la **capa de red y comunicación HTTP** (aceptar conexiones, parsear JSON, enviar respuestas). No sabe nada de SQLite.
2. **`BaseDatosSQL`**: Su única responsabilidad es la **persistencia de datos** en SQLite. No sabe nada de HTTP ni de sockets.
3. **`Usuario`**: Su única responsabilidad es **representar los datos** de un usuario. No sabe de HTTP ni de bases de datos.

### 📊 Diagrama de Relaciones (UML)

```text
┌──────────────────────────┐
│         Servidor         │
│──────────────────────────│
│ - puerto: int            │
│ - socketServidor: int    │
│ - baseDatos: BaseDatosSQL│ ◆ (Composición)
│──────────────────────────│
│ + ejecutar()             │
│ - procesarPOST()         │
│ - enviarRespuesta()      │
└────────────┬─────────────┘
             │
             │ tiene
             ▼
┌──────────────────────────┐
│       BaseDatosSQL       │
│──────────────────────────│
│ - db: sqlite3*           │
│ - rutaArchivo: string    │
│──────────────────────────│
│ + conectar()             │
│ + guardarUsuario()       │
│ + listarUsuarios()       │
└────────────┬─────────────┘
             │
             │ usa (dependencia)
             ▼
┌──────────────────────────┐
│        Usuario           │
│──────────────────────────│
│ - nombre: string         │
│ - usuario: string        │
│ - contrasena: string     │
│ - rol: string            │
│──────────────────────────│
│ + getters/setters        │
└──────────────────────────┘
