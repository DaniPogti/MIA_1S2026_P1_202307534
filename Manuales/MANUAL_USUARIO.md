# Manual de Usuario — ExtreamFS
## Sistema de Archivos EXT2 Simulado
### MIA 1S2026 — Proyecto 1 | Carnet: 202307534

---

## Tabla de Contenidos

1. [Introducción](#1-introducción)
2. [Requisitos del Sistema](#2-requisitos-del-sistema)
3. [Instalación e Inicio del Sistema](#3-instalación-e-inicio-del-sistema)
4. [Descripción de la Interfaz](#4-descripción-de-la-interfaz)
5. [Flujo de Trabajo Básico](#5-flujo-de-trabajo-básico)
6. [Referencia de Comandos](#6-referencia-de-comandos)
   - 6.1 [Gestión de Discos](#61-gestión-de-discos)
   - 6.2 [Gestión de Particiones](#62-gestión-de-particiones)
   - 6.3 [Montaje de Particiones](#63-montaje-de-particiones)
   - 6.4 [Sistema de Archivos EXT2](#64-sistema-de-archivos-ext2)
   - 6.5 [Gestión de Usuarios y Grupos](#65-gestión-de-usuarios-y-grupos)
   - 6.6 [Gestión de Archivos y Carpetas](#66-gestión-de-archivos-y-carpetas)
7. [Reportes del Sistema](#7-reportes-del-sistema)
8. [Scripts (.smia)](#8-scripts-smia)
9. [Interpretación de la Salida](#9-interpretación-de-la-salida)
10. [Reporte Erroes](#10-resolución-de-problemas-comunes)

---

## 1. Introducción

ExtreamFS es una aplicación web que simula un sistema de archivos EXT2 sobre archivos binarios .mia. Permite crear discos virtuales, gestionar particiones, formatear volúmenes, administrar usuarios y archivos, y generar reportes visuales del estado interno del sistema.

La aplicación se divide en tres capas:

```
┌─────────────────────────────────────┐
│        Navegador Web React          │   Interfaz de usuario 
├─────────────────────────────────────┤
│    Middleware Node.js Express       │   API REST 
├─────────────────────────────────────┤
│      Backend C++                    │   Motor de simulación EXT2
└─────────────────────────────────────┘
```

---

## 2. Requisitos del Sistema

| Componente | Requisito |
|---|---|
| Sistema Operativo | GNU/Linux (distribución física) |
| Compilador | g++ con soporte para C++17 |
| Node.js | v14 o superior |
| npm | v6 o superior |
| Navegador | Chrome, Firefox o cualquier navegador moderno |
| Herramientas | `make`, `g++` instalados en el sistema |


---

## 3. Instalación e Inicio del Sistema

### Paso 1 — Compilar el Backend

Abrir una terminal en la carpeta del backend y ejecutar:

```bash
cd backend/
make
```

Salida esperada:
```
g++ -std=c++17 -Wall -Wextra -I include -c src/main.cpp -o build/main.o
...
Compilación exitosa: extreamfs
```

Al finalizar se genera el ejecutable extreamfs dentro de backend.

Para limpiar los archivos compilados y recompilar desde cero:
```bash
make clean
make
```

---

### Paso 2 — Iniciar el Servidor Middleware

En la misma carpeta `backend/`, iniciar el servidor Express:

```bash
node server.js
```

Salida esperada:
```
Servidor corriendo en http://localhost:5000
```

El servidor queda escuchando en el puerto **5000** y sirve como puente entre el frontend y el ejecutable C++.

---

### Paso 3 — Iniciar el Frontend

En otra terminal, navegar a la carpeta `frontend/` e iniciar la aplicación React:

```bash
cd frontend/
npm install      # Solo la primera vez
npm start
```

El navegador se abrirá automáticamente en `http://localhost:3000`.

---

### Resumen de Terminales

| Terminal | Carpeta | Comando | Propósito |
|---|---|---|---|
| Terminal 1 | `backend/` | `make` | Compilar extreamfs |
| Terminal 2 | `backend/` | `node server.js` | Iniciar API REST |
| Terminal 3 | `frontend/` | `npm start` | Iniciar interfaz web |

---

## 4. Descripción de la Interfaz

![alt text](image.png)

---

### 4.1 Panel de Entrada de Comandos 

| Elemento | Descripción |
|---|---|
| **Área de texto** | Campo editable donde se escriben o pegan los comandos, uno por línea. |
| **Botón "Cargar Script"** | Abre un diálogo del sistema operativo para seleccionar un archivo .mia o .txt. Al cargarlo, su contenido se coloca automáticamente en el área de texto. |
| **Botón "Limpiar"** | Borra todo el contenido del área de texto de entrada. |
| **Contador de líneas/caracteres** | Indicador en tiempo real que muestra cuántas líneas y caracteres contiene el texto actual. |
| **Botón "Ejecutar Comandos"** | Envía todos los comandos del área de texto al backend para su procesamiento. Se deshabilita mientras hay una ejecución en curso (muestra "Ejecutando..."). |

![alt text](image-1.png)


---

### 4.3 Panel de Salida de Comandos 
| Elemento | Descripción |
|---|---|
| **Área de resultados** | Muestra cada línea de respuesta del sistema con un marcador de tiempo. |
| **Botón "Limpiar Salida"** | Elimina todo el historial de salida visible. |
| **Auto-scroll** | El panel se desplaza automáticamente hacia abajo al recibir nueva salida. |

> ![alt text](image-2.png)

---

## 5. Flujo de Trabajo 

### 5.1 Escribir y ejecutar comandos manualmente

1. Hacer clic en el área de texto del panel izquierda.
2. Escribir los comandos deseados, uno por línea.
3. Hacer clic en Ejecutar Comandos.
4. Ver los resultados en el panel derecha.

![alt text](image-4.png)![alt text](image-5.png)

---

### 5.2 Cargar un script .mia

1. Hacer clic en el botón Cargar Script del panel izquierda.
2. En el diálogo, seleccionar el archivo con extensión .mia o .txt.
3. El contenido del script se cargará automáticamente en el área de texto.
4. Hacer clic en Ejecutar Comandos.

![alt text](image-3.png) 

![alt text](image-6.png)

---

### 5.3 Usar comentarios en los scripts

Las líneas que comienzan con # son tratadas como comentarios. No se envían al backend, pero sí se muestran en el área de salida con formato especial para documentar el script visualmente.


![alt text](image-7.png)

---

### 5.4 Flujo completo 

El orden típico de operaciones es el siguiente:

```
1. MKDISK   Crear el disco virtual (.mia)
2. FDISK    Crear particiones
3. MOUNT    Montar una partición
4. MKFS     Formatear a EXT2
5. LOGIN    Iniciar sesión como root
6. MKGRP / MKUSR  Crear grupos y usuarios (opcional)
7. MKDIR / MKFILE  Crear carpetas y archivos
8. REP      Generar reportes para verificar el estado
9. LOGOUT   Cerrar sesión
```

---

## 6. Referencia de Comandos

Los parámetros se escriben con guion: `-parametro=valor`
Si el valor contiene espacios, se encierra entre comillas dobles: `-path="/ruta con espacios/disco.mia"`
Los parámetros marcados con * son **obligatorios**.

---

### 6.1 Gestión de Discos

#### MKDISK — Crear disco virtual

Crea un archivo binario `.mia` que representa un disco duro virtual.

| Parámetro | Tipo | Obligatorio | Descripción |
|---|---|---|---|
| `-size` | entero | x | Tamaño del disco |
| `-path` | cadena | x | Ruta absoluta del archivo `.mia` a crear |
| `-unit` | `B` / `K` / `M` | - | Unidad del tamaño (default: `M`) |
| `-fit` | `BF` / `FF` / `WF` | - | Tipo de ajuste para particiones (default: `FF`) |


![alt text](image-8.png)
---

#### RMDISK — Eliminar disco virtual

Elimina permanentemente un archivo .mia del sistema de archivos.

| Parámetro | Tipo | Obligatorio | Descripción |
|---|---|---|---|
| `-path` | cadena | x | Ruta absoluta del disco a eliminar |



Esta operación es irreversible. Se mostrará un mensaje de error si el disco no existe.

![alt text](image-9.png)

---

### 6.2 Gestión de Particiones

#### FDISK — Crear, eliminar o modificar particiones

Administra las particiones del MBR y la cadena de EBRs para particiones lógicas.

| Parámetro | Tipo | Obligatorio | Descripción |
|---|---|---|---|
| `-size` | entero | x | Tamaño de la partición |
| `-path` | cadena | x | Ruta del disco sobre el que se opera |
| `-name` | cadena | x | Nombre único de la partición (máx. 16 chars) |
| `-unit` | `B` / `K` / `M` | - | Unidad de tamaño (default: `K`) |
| `-type` | `P` / `E` / `L` | - | Tipo: Primaria, Extendida o Lógica (default: `P`) |
| `-fit` | `BF` / `FF` / `WF` | - | Tipo de ajuste (default: `WF`) |
| `-delete` | `fast` / `full` | - | Eliminar la partición |
| `-add` | entero | - | Añadir o reducir espacio (positivo/negativo) |

![alt text](image-10.png)


---

### 6.3 Montaje de Particiones

#### MOUNT — Montar una partición

Asigna un identificador único a una partición para poder operarla con MKFS y otros comandos.

| Parámetro | Tipo | Obligatorio | Descripción |
|---|---|---|---|
| `-path` | cadena | X | Ruta del disco |
| `-name` | cadena | X | Nombre de la partición a montar |

![alt text](image-11.png)

---

#### MOUNTED — Listar particiones montadas

Muestra todas las particiones actualmente montadas en la sesión.

![alt text](image-12.png)

---

### 6.4 Sistema de Archivos EXT2

#### MKFS — Formatear partición

Aplica el formato EXT2 a una partición montada, inicializando el Superbloque, bitmaps, inodos y bloques. Crea automáticamente la estructura base (`/`, `/users/users.txt`).

| Parámetro | Tipo | Obligatorio | Descripción |
|---|---|---|---|
| `-id` | cadena | X | ID de la partición montada |
| `-type` | `full` / `fast` | - | Tipo de formato (default: `fast`) |
| `-fs` | `2s` / `3s` | - | Versión del sistema de archivos (default: `2s`) |


![alt text](image-13.png)

---

#### CAT — Mostrar contenido de un archivo

Muestra el contenido de un archivo del sistema EXT2 en el panel de salida.

| Parámetro | Tipo | Obligatorio | Descripción |
|---|---|---|---|
| `-file` | cadena | X | Ruta absoluta del archivo dentro del sistema |

Requiere una sesión activa con LOGIN.

![alt text](image-14.png)

---

### 6.5 Gestión de Usuarios y Grupos

> Todos los comandos de esta sección requieren haber iniciado sesión como `root`.

#### LOGIN — Iniciar sesión

| Parámetro | Tipo | Obligatorio | Descripción |
|---|---|---|---|
| `-user` | cadena | x | Nombre de usuario |
| `-pass` | cadena | x | Contraseña |
| `-id` | cadena | x | ID de la partición montada |

![alt text](image-15.png)

---

#### LOGOUT — Cerrar sesión

No recibe parámetros. Cierra la sesión activa.

![alt text](image-16.png)

---

#### MKGRP — Crear grupo

| Parámetro | Tipo | Obligatorio | Descripción |
|---|---|---|---|
| `-name` | cadena | x | Nombre del grupo (máx. 10 chars) |

![alt text](image-17.png)

---

#### RMGRP — Eliminar grupo

| Parámetro | Tipo | Obligatorio | Descripción |
|---|---|---|---|
| `-name` | cadena | x | Nombre del grupo a eliminar |

![alt text](image-18.png)

---

#### MKUSR — Crear usuario

| Parámetro | Tipo | Obligatorio | Descripción |
|---|---|---|---|
| `-user` | cadena | x | Nombre de usuario (máx. 10 chars) |
| `-pass` | cadena | x | Contraseña (máx. 10 chars) |
| `-grp` | cadena | x | Grupo al que pertenece |

![alt text](image-19.png)

---

#### RMUSR — Eliminar usuario

| Parámetro | Tipo | Obligatorio | Descripción |
|---|---|---|---|
| `-user` | cadena | x | Nombre del usuario a eliminar |

![alt text](image-20.png)

---

#### CHGRP — Cambiar grupo de un usuario

| Parámetro | Tipo | Obligatorio | Descripción |
|---|---|---|---|
| `-user` | cadena | x | Nombre del usuario |
| `-grp` | cadena | x | Nuevo grupo para el usuario |

![alt text](image-21.png)

---

### 6.6 Gestión de Archivos y Carpetas

#### MKDIR — Crear carpeta(s)

Crea un directorio dentro del sistema EXT2. Puede crear recursivamente toda la ruta si no existe.

| Parámetro | Tipo | Obligatorio | Descripción |
|---|---|---|---|
| `-path` | cadena | x | Ruta absoluta del directorio a crear |
| `-p` | flag | - | Crea todas las carpetas padres que no existan |

![alt text](image-22.png)

---

#### MKFILE — Crear archivo

Crea un archivo en el sistema EXT2. Puede generarlo con contenido de tamaño específico o con el contenido de un archivo del sistema real.

| Parámetro | Tipo | Obligatorio | Descripción |
|---|---|---|---|
| `-path` | cadena | x | Ruta absoluta del archivo a crear |
| `-r` | flag | - | Crea las carpetas padres si no existen |
| `-size` | entero | - | Tamaño en bytes (se rellena con `0`s) |
| `-cont` | cadena | - | Ruta de un archivo del sistema real cuyo contenido se copia |

![alt text](image-23.png)

---

## 7. Reportes del Sistema

Los reportes se generan con el comando rep y se guardan como archivos HTML. Pueden ser abiertos en el navegador tras ser generados.

**Sintaxis general:**
```
rep -id=<id_particion> -path=<ruta_salida.html> -name=<tipo_reporte>
```

| Reporte | Nombre (`-name`) | Descripción |
|---|---|---|
| MBR | `mbr` | Estructura del Master Boot Record con las 4 entradas de partición |
| Disco | `disk` | Mapa visual del disco mostrando espacio libre y ocupado por partición |
| Superbloque | `sb` | Todos los campos del Superbloque de la partición formateada |
| Inodo | `inode` | Tabla de todos los inodos del sistema con sus atributos |
| Bloque | `block` | Tabla de todos los bloques con su tipo y contenido |
| Bitmap Inodos | `bm_inode` | Mapa de bits de inodos (`0` = libre, `1` = ocupado) |
| Bitmap Bloques | `bm_block` | Mapa de bits de bloques (`0` = libre, `1` = ocupado) |
| Árbol | `tree` | Árbol jerárquico de directorios y archivos |
| Archivo | `file` | Contenido completo de un archivo específico |
| Listado | `ls` | Listado de archivos y carpetas de un directorio (similar a `ls -l`) |


![alt text](image-24.png)

![alt text](image-25.png)

![alt text](image-26.png)

![alt text](image-41.png)

![alt text](image-42.png)

![alt text](image-43.png)

![alt text](image-44.png)
---

## 8. Scripts 

### Cómo cargar y ejecutar el script

1. Guardar el script con extensión .mia.
2. Hacer clic en Cargar Scripten el panel izquierda .
3. Seleccionar el archivo en el diálogo.
4. Hacer clic en Ejecutar Comandos.

![alt text](image-27.png)

---

## 9. Interpretación de la Salida

Cada línea en el panel de salida tiene un marcador de tiempo y un color según su tipo:

| Tipo | Color | Prefijo en Backend | Descripción |
|---|---|---|---|
| **Información** | Azul claro | `[INFO]` | Mensajes informativos generales |
| **Éxito** | Verde claro | `[SUCCESS]` | Operación completada exitosamente |
| **Error** | Rojo | `[ERROR]` | Operación fallida con descripción del problema |
| **Advertencia** | Amarillo/naranja | `[WARNING]` | Posible problema o situación a revisar |
| **Comentario** | Gris / cursiva | Líneas con `#` | Comentarios del script (no se ejecutan) |
| **Comando** | Color de acento | `> comando` | Echo del comando que se está ejecutando |
| **Separador** | — | `━━━━━` | Delimitador visual entre ejecuciones |


![alt text](image-28.png)

---

## 10. Reporte de Errores

### `[ERROR] Errores de Creacion de discos

![alt text](image-29.png)
![alt text](image-32.png)
![alt text](image-33.png)
---

### `[ERROR] Error de particiones


![alt text](image-30.png)
![alt text](image-34.png)
![alt text](image-35.png)
![alt text](image-36.png)

---

### `[ERROR] Manejo de Errores externos

![alt text](image-31.png)
![alt text](image-37.png)
![alt text](image-38.png)
![alt text](image-39.png)
![alt text](image-40.png)


