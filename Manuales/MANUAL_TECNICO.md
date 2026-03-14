# Manual Técnico — ExtreamFS
## Sistema de Archivos EXT2 Simulado

**Universidad San Carlos de Guatemala**  
**Facultad de Ingeniería — Ingeniería en Ciencias y Sistemas**  
**Laboratorio Manejo e Implelmentacion de archivos —20 26**  
**Carnet:** 202307534
**Nombre:** Daniel Alejandro Porillo Gacia 

---

## Índice

1. [Descripción de la Arquitectura del Sistema](#1-descripción-de-la-arquitectura-del-sistema)
   - 1.1 Visión General
   - 1.2 Frontend (React)
   - 1.3 Middleware (Node.js + Express)
   - 1.4 Backend (C++)
   - 1.5 Flujo de Comunicación
2. [Explicación de las Estructuras de Datos](#2-explicación-de-las-estructuras-de-datos)
   - 2.1 Archivo de Disco (.mia)
   - 2.2 Master Boot Record (MBR)
   - 2.3 Partition
   - 2.4 Extended Boot Record (EBR)
   - 2.5 SuperBlock
   - 2.6 Inodo (Inode)
   - 2.7 Bloques
   - 2.8 Bitmaps
   - 2.9 Distribución en disco de EXT2
3. [Descripción de los Comandos Implementados](#3-descripción-de-los-comandos-implementados)
   - 3.1 MKDISK
   - 3.2 RMDISK
   - 3.3 FDISK
   - 3.4 MOUNT
   - 3.5 MOUNTED
   - 3.6 MKFS
   - 3.7 CAT
   - 3.8 LOGIN
   - 3.9 LOGOUT
   - 3.10 MKGRP
   - 3.11 RMGRP
   - 3.12 MKUSR
   - 3.13 RMUSR
   - 3.14 CHGRP
   - 3.15 MKFILE
   - 3.16 MKDIR
   - 3.17 REP

---

## 1. Descripción de la Arquitectura del Sistema

### 1.1 Visión General

ExtreamFS es una aplicación web que simula un sistema de archivos EXT2 completo. La arquitectura separa responsabilidades en tres módulos:

```
┌─────────────────────────────────────────────────────────────┐
│                        NAVEGADOR WEB                        │
│                                                             │
│   ┌───────────────────────────────────────────────────┐    │
│   │              FRONTEND (React)                      │    │
│   │   - Área de entrada de comandos                   │    │
│   │   - Área de salida de resultados                  │    │
│   │   - Carga de scripts .mia                        │    │
│   └────────────────────┬──────────────────────────────┘    │
└────────────────────────│────────────────────────────────────┘
                         │ HTTP / REST API
                         │ (JSON)
┌────────────────────────▼────────────────────────────────────┐
│               (Node.js + Express)                  │
│   - Servidor HTTP en puerto 5000                            │
│   - Endpoints: POST /api/execute, POST /api/execute-file    │
│   - Retorna output como JSON al frontend                    │
└────────────────────────┬────────────────────────────────────┘
                         │ 
                         │ 
┌────────────────────────▼────────────────────────────────────┐
│                 BACKEND (C++ — extreamfs)                    │
│   - Parser de comandos y parámetros                         │
│   - Ejecución de comandos sobre archivos .mia               │
│   - Implementación completa de EXT2                         │
│   - Generación de reportes                              │
└────────────────────────┬────────────────────────────────────┘
                         │ lectura/escritura binaria
                         ▼
             ┌───────────────────────┐
             │   Archivos .mia       │
             │  (discos simulados)   │
             └───────────────────────┘
```

### 1.2 Frontend (React)

El frontend está desarrollado en **React** y se ubica en el directorio frontend/. Contiene los siguientes componentes principales:

| Componente | Archivo | Responsabilidad |
|---|---|---|
| App | src/App.js | Estado global, maneja carga de archivos y ejecución |
| CommandInput| src/components/CommandInput.js | Área de texto de entrada y botones|
| CommandOutput | src/components/CommandOutput.js | Área de salida|
| api | src/services/api.js | llamadas HTTP  |

**Funcionalidades:**
- Área de texto para escritura manual de comandos.
- Botón Cargar Scriptque abre un selector de archivo .mia y carga su contenido en el área de entrada.
- Botón Ejecutar que envía los comandos al backend y muestra los resultados.
- Los comentarios (líneas que inician con `#`) se muestran en el área de salida con estilo diferenciado.
- Los mensajes de error, éxito e información se distinguen visualmente por color.

### 1.3 Middleware Node.js + Express

Ubicado en backend/server.js, actúa como puente entre el frontend y el binario C++. Se ejecuta en el **puerto 5000**.

**Endpoints expuestos:**

| Método | Ruta | Descripción |
|---|---|---|
| POST | /api/execute| Ejecuta uno o varios comandos enviados como JSON |
| POST | /api/execute-file | Ejecuta el contenido de un script completo |


### 1.4 Backend (C++)

El backend está implementado íntegramente en C++ y se compila con g++ usando el Makefile dentro del  backend. El ejecutable resultante es extreamfs.

**Estructura del código fuente:**

```
backend/
├── src/
│   ├── main.cpp                    
│   ├── commands/
│   │   ├── MkdiskCommand.cpp        Crear disco
│   │   ├── RmdiskCommand.cpp        Eliminar disco
│   │   ├── FdiskCommand.cpp         Administrar particiones
│   │   ├── MountCommand.cpp         Montar partición
│   │   ├── MountedCommand.cpp       Listar montadas
│   │   ├── MkfsCommand.cpp          Formatear partición EXT2
│   │   ├── CatCommand.cpp           Mostrar contenido de archivo
│   │   ├── LoginCommand.cpp         Iniciar sesión
│   │   ├── LogoutCommand.cpp        Cerrar sesión
│   │   ├── MkgrpCommand.cpp         Crear grupo
│   │   ├── RmgrpCommand.cpp         Eliminar grupo
│   │   ├── MkusrCommand.cpp         Crear usuario
│   │   ├── RmusrCommand.cpp        Eliminar usuario
│   │   ├── ChgrpCommand.cpp         Cambiar grupo de usuario
│   │   ├── MkfileCommand.cpp        Crear archivo
│   │   ├── MkdirCommand.cpp        Crear carpeta
│   │   └── RepCommand.cpp           Generar reportes 
│   ├── structures/
│   │   ├── MBR.cpp, Partition.cpp, EBR.cpp
│   │   ├── SuperBlock.cpp, Inode.cpp, Block.cpp
│   └── utils/
│       ├── Parser.cpp               Tokenización de comandos
│       ├── FileManager.cpp          Operaciones de E/S en .mia
│       ├── MountManager.cpp         Gestión en memoria de particiones montadas
│       ├── SessionManager.cpp       Control de sesión activa
│       ├── EXT2Helper.cpp           Operaciones sobre EXT2
│       └── UserHelper.cpp           Lectura y escritura de users.txt
```

### 1.5 Flujo de Comunicación

Aqui se muestra el ciclo de comandos desde que el usuario lo escribe hasta que se ejecuta:

```
-Usuario escribe comando en el frontend
        
-App.js separa comentarios de comandos reales

-api.js envía POST 

-server.js envía comandos 

-main.cpp lee línea por línea 

-Parser.cpp tokeniza línea nombre del comando y mapa de parámetros
     
-Se instancia el Command: leer, escribir, consultar particiones, sesiones 
     
-JSON retornado al frontend
        
```

---

## 2. Explicación de las Estructuras de Datos

Todas las estructuras se serializan directamente en binario dentro del archivo .mia.

### 2.1 Archivo de Disco (.mia)

Archivo binario de tamaño fijo que representa un disco virtual. Al crearse se llena con ceros binarios. Su tamaño no cambia.

**Distribución física antes de formatear:**

```
┌─────────────────┐  
│      MBR        │  
├─────────────────┤  
│   Partición 1   │  
├─────────────────┤
│   Partición 2   │
├─────────────────┤
│       ...       │
├─────────────────┤
│  Espacio libre  │
└─────────────────┘  
```

### 2.2 Master Boot Record (MBR)

Estructura escrita en el byte 0 del archivo. Contiene la descripción global del disco.

```

mbr_tamano  Tamaño total del disco en bytes

mbr_fecha_creacion Timestamp de creación del disco

mbr_dsk_signature Número aleatorio único 

dsk_fit juste: Best, First, Worst

Partition mbr_partitions Descriptor de las 4 particiones

```

 Es el punto de entrada para toda operación de lectura del disco para conocer cuántas particiones existen, su posición y tamaño.


### 2.3 Partition

 Define el espacio reservado para cada partición. Una partición Primaria puede contener directamente las estructuras EXT2. Una partición Extendida contiene una lista enlazada de EBRs que describen las particiones lógicas.

### 2.4 Extended Boot Record (EBR)

se escribe al inicio de una partición lógica dentro de la partición extendida. Funcionan como una lista enlazada en disco.

```cpp
struct EBR {
    char part_mount;   // '0' = no montada, '1' = montada
    char part_fit;     // 'B', 'F' o 'W'
    int  part_start;   // Byte de inicio de esta partición lógica
    int  part_s;       // Tamaño de esta partición lógica en bytes
    int  part_next;    // Byte donde está el siguiente EBR (-1 si es el último)
    char part_name[16];
};
```
Permite tener más de 4 particiones en un disco distribuyéndolas dentro de la zona extendida. El primer EBR se crea automáticamente al crear la partición extendida.

### 2.5 SuperBlock

Se escribe una única vez al inicio de la zona de datos de una partición formateada.

```cpp
struct SuperBlock {
    int    s_filesystem_type;   // 2 (identifica EXT2)
    int    s_inodes_count;      // Total de inodos disponibles
    int    s_blocks_count;      // Total de bloques disponibles
    int    s_free_blocks_count; // Bloques libres actuales
    int    s_free_inodes_count; // Inodos libres actuales
    time_t s_mtime;             // Última fecha de montaje
    time_t s_umtime;            // Última fecha de desmontaje
    int    s_mnt_count;         // Número de veces montado
    int    s_magic;             // 0xEF53 (identificador EXT2)
    int    s_inode_s;           // sizeof(Inode)
    int    s_block_s;           // sizeof(Block) = 64
    int    s_firts_ino;         // Índice del primer inodo libre
    int    s_first_blo;         // Índice del primer bloque libre
    int    s_bm_inode_start;    // Byte absoluto donde inicia el bitmap de inodos
    int    s_bm_block_start;    // Byte absoluto donde inicia el bitmap de bloques
    int    s_inode_start;       // Byte absoluto donde inicia la tabla de inodos
    int    s_block_start;       // Byte absoluto donde inicia la tabla de bloques
};
```

Es la tabla de contenidos de la partición. Cada operación debe actualizar los contadores de elementos libres.

### 2.6 Inodo (Inode)

Un inodo describe un archivo o una carpeta. Hay exactamente un inodo por cada archivo o carpeta en el sistema.

```cpp
struct Inode {
    int    i_uid;        // UID del propietario
    int    i_gid;        // GID del grupo
    int    i_s;          // Tamaño del contenido en bytes
    time_t i_atime;      // Último acceso de lectura
    time_t i_ctime;      // Fecha de creación
    time_t i_mtime;      // Última modificación
    int    i_block[15];  // Apuntadores a bloques (índices, no bytes)
    char   i_type;       // '0' = carpeta, '1' = archivo
    char   i_perm[3];    // Permisos UGO en octal (ej: "664", "755")
};
```

### 2.7 Bloques

Todas las estructuras de bloque tienen 64 bytes. El tipo de bloque depende del tipo del inodo que lo referencia.

#### 2.7.1 FolderBlock — Bloque de Carpeta

```cpp
struct Content {
    char b_name[12];  // Nombre del archivo/carpeta que contiene
    int  b_inodo;     // Índice del inodo destino (-1 si vacío)
};

struct FolderBlock {
    Content b_content[4];  // 4 entradas de directorio
};
// Tamaño: 4 × (12 + 4) = 64 bytes
```


#### 2.7.2 FileBlock — Bloque de Archivo

```cpp
struct FileBlock {
    char b_content[64];  // 64 bytes de contenido de texto/binario
};
```

Para archivos mayores a 64 bytes, el inodo encadena múltiples FileBlock a través de sus apuntadores directos e indirectos.

#### 2.7.3 PointerBlock — Bloque de Apuntadores

```cpp
struct PointerBlock {
    int b_pointers[16];  // 16 índices de bloque (-1 si no usado)
};
// Tamaño: 16 × 4 = 64 bytes
```
 Expande la capacidad de almacenamiento de archivos grandes.

### 2.8 Bitmaps

Los bitmaps son arreglos de bytes donde cada byte representa el estado de un inodo o bloque:

- 0 libre / disponible
- 1 ocupado / en uso

Los reportes bm_inode y bm_block muestran estos bitmaps en formato de texto.

### 2.9 Distribución en Disco de EXT2

Una vez formateada, la zona de una partición primaria queda organizada así:

```
┌──────────────────────────────────────┐  
│           SuperBlock                 │ 
├──────────────────────────────────────┤  s_bm_inode_start
│         Bitmap de Inodos             │  
├──────────────────────────────────────┤  s_bm_block_start
│         Bitmap de Bloques            │  
├──────────────────────────────────────┤  
│         Tabla de Inodos              │  
├──────────────────────────────────────┤  
│         Tabla de Bloques             │  
└──────────────────────────────────────┘  
```

---

## 3. Descripción de los Comandos

---

### 3.1 MKDISK

Crea un archivo binario vacío que simula un disco duro. Escribe el MBR en el primer sector.

**Parámetros:**

| Parámetro | Categoría | Descripción |
|---|---|---|
| -size | Obligatorio | Tamaño del disco. Debe ser > 0. |
| -unit | Opcional | Unidad: K (Kilobytes) o M (Megabytes). Default: M. |
| -fit | Opcional | Ajuste: BF (Best), FF (First), WF (Worst). Default: FF. |
| -path | Obligatorio | Ruta donde se creará el archivo .mia. Se crean los directorios si no existen. |

**Efecto en disco:** Crea el archivo .mia del tamaño especificado, relleno de ceros, con el MBR escrito al inicio. Las 4 particiones del MBR se inicializan como no usadas.

---

### 3.2 RMDISK

Elimina un archivo .mia del sistema de archivos real. Desmonta todas las particiones del disco de la memoria si estaban montadas.

**Parámetros:**

| Parámetro | Categoría | Descripción |
|---|---|---|
| -path | Obligatorio | Ruta del archivo .mia a eliminar. Error si no existe. |

El archivo .mia es eliminado permanentemente.


---

### 3.3 FDISK

Administra particiones dentro de un disco. Permite crear particiones Primarias, Extendidas y Lógicas. Aplica los algoritmos de ajuste para ubicar el espacio disponible.

**Parámetros:**

| Parámetro | Categoría | Descripción |
|---|---|---|
| -size | Obligatorio | Tamaño de la partición. Debe ser > 0. |
| -unit | Opcional | Unidad: B (bytes), K (Kilobytes), M (Megabytes). Default: K. |
| -path | Obligatorio | Ruta del archivo .mia donde se creará la partición. |
| -type | Opcional | Tipo de partición: P (Primaria), E (Extendida), L (Lógica). Default: P. |
| -fit | Opcional | Ajuste: BF, FF, WF. Default: WF. |
| -name | Obligatorio | Nombre único para la partición dentro del disco. |



 Actualiza el MBR en el archivo .mia, marcando el espacio asignado a la nueva partición. Para particiones Extendidas, escribe también el primer EBR.

---

### 3.4 MOUNT

Monta una partición previamente creada, registrándola en memoria RAM con un ID único. No modifica el disco.

**Parámetros:**

| Parámetro | Categoría | Descripción |
|---|---|---|
| -path | Obligatorio | Ruta del archivo .mia que contiene la partición. |
| -name | Obligatorio | Nombre de la partición a montar. Error si no existe. |

Registra la partición en MountManage con su ID, ruta y nombre. Actualiza part_status, part_correlative y part_id en el MBR del disco.


---

### 3.5 MOUNTED

Lista todas las particiones actualmente montadas en memoria.Imprime en consola el listado de todas las particiones montadas con su ID, ruta y nombre.

---

### 3.6 MKFS

Formatea una partición montada con el sistema de archivos EXT2. Inicializa el SuperBlock, bitmaps, tabla de inodos, tabla de bloques y crea la estructura inicial del sistema de archivos.

**Parámetros:**

| Parámetro | Categoría | Descripción |
|---|---|---|
| -id | Obligatorio | ID de la partición montada (ej: 341A). |
| -type | Opcional | Tipo de formateo: full. Default: full. |

Calcula número de inodos, escribe el SuperBlock al inicio de la partición, Inicializa el bitmap de inodos ,inicializa el bitmap de bloques, inicializa la tabla de inodos, la tabla de bloques ,crea el inodo raíz y crea users.txt en la raíz con el contenido inicial:
   ```
   1, G, root
   1, U, root, root, 123
   ```

---

### 3.7 CAT

Muestra el contenido de uno o varios archivos en la partición de la sesión activa. Requiere sesión activa y permisos de lectura.

**Parámetros:**

| Parámetro | Categoría | Descripción |
|---|---|---|
| -file1 | Obligatorio | Ruta del primer archivo a mostrar. |
| -file2..N | Opcional | Rutas de archivos adicionales. Se concatenan en orden. |

Lee el contenido de cada archivo siguiendo la cadena de bloques del inodo y lo imprime en stdout. 

Comprueba si el usuario activo tiene permiso de lectura sobre el archivo.


### 3.8 LOGIN

Inicia una sesión de usuario en el sistema. Verifica la existencia del usuario y contraseña en users.txt de la partición indicada. Solo puede existir una sesión activa a la vez.

**Parámetros:**

| Parámetro | Categoría | Descripción |
|---|---|---|
| `-user` | Obligatorio | Nombre de usuario (sensible a mayúsculas). |
| `-pass` | Obligatorio | Contraseña (sensible a mayúsculas). |
| `-id` | Obligatorio | ID de la partición montada sobre la que se opera. |

Registra la sesión activa en SessionManager con usuario, grupo, UID, GID y partición. Todos los comandos posteriores se ejecutan en contexto de este usuario.

### 3.9 LOGOUT

Cierra la sesión activa. No recibe parámetros. Error si no hay sesión iniciada.

Limpia el estado en SessionManager. Después de esto, los comandos que requieren sesión activa devolverán error.

---

### 3.10 MKGRP

Crea un nuevo grupo en users.txt. Solo puede ejecutarlo el usuario root.

**Parámetros:**

| Parámetro | Categoría | Descripción |
|---|---|---|
| -name | Obligatorio | Nombre del grupo (máx. 10 caracteres). Error si ya existe. |

Lee users.txt, le agrega la línea N, G, nombre\n con el siguiente GID disponible y la reescribe.

---

### 3.11 RMGRP

Elimina un grupo existente marcándolo con GID 0 en users.txt. Solo puede ejecutarlo root.

**Parámetros:**

| Parámetro | Categoría | Descripción |
|---|---|---|
| -name | Obligatorio | Nombre del grupo a eliminar. Error si no existe. |

Actualiza la línea del grupo en users.txt cambiando su ID a 0.


---

### 3.12 MKUSR

Crea un nuevo usuario en users.txt. Solo puede ejecutarlo root. El usuario se asocia a un grupo existente.

**Parámetros:**

| Parámetro | Categoría | Descripción |
|---|---|---|
| -user | Obligatorio | Nombre del usuario (máx. 10 caracteres). Error si ya existe. |
| -pass | Obligatorio | Contraseña (máx. 10 caracteres). |
| -grp | Obligatorio | Nombre del grupo al que pertenece. Error si el grupo no existe o está eliminado. |

Agrega la línea N, U, grupo, usuario, contraseña\nal final de users.txt.


---

### 3.13 RMUSR

Elimina un usuario 0 en users.txt. Solo puede ejecutarlo root.

**Parámetros:**

| Parámetro | Categoría | Descripción |
|---|---|---|
| `-user` | Obligatorio | Nombre del usuario a eliminar. Error si no existe. |

 Actualiza la línea del usuario en users.txt cambiando su ID a 0.


### 3.14 CHGRP

Cambia el grupo al que pertenece un usuario en users.txt. Solo puede ejecutarlo root.

**Parámetros:**

| Parámetro | Categoría | Descripción |
|---|---|---|
| -user | Obligatorio | Nombre del usuario. Error si no existe. |
| -grp | Obligatorio | Nombre del nuevo grupo. Error si no existe o está eliminado. |

Actualiza el campo de grupo en la línea correspondiente del usuario en users.txt.

---

### 3.15 MKFILE

Crea un archivo en el sistema de archivos EXT2 de la partición activa. El propietario es el usuario de la sesión actual.

**Parámetros:**

| Parámetro | Categoría | Descripción |
|---|---|---|
| -path | Obligatorio | Ruta completa del archivo a crear. Error si el directorio padre no existe (a menos que se use -r). |
| -r | Opcional | Crea los directorios padre que no existan. No recibe valor. |
| -size | Opcional | Tamaño en bytes del archivo. El contenido serán los dígitos 0123456789 repetidos. Default: 0 bytes. |
| -cont | Opcional | Ruta en el disco real (computadora) cuyo contenido se usará para el archivo. Tiene prioridad sobre -size. |

Busca o crea los inodos de los directorios padre siguiendo la ruta. Asigna un inodo libre y lo configura como archivo. Reserva los bloques necesarios para almacenar el contenido.Usa bloques indirectos automáticamente si el tamaño supera 12 × 64 = 768 bytes.actualiza el bitmap de inodos, bitmap de bloques y contadores del SuperBlock.Agrega la entrada del archivo en el FolderBlock del directorio padre.

---

### 3.16 MKDIR

Crea un directorio en el sistema de archivos EXT2. El propietario es el usuario de la sesión actual, con permisos .

**Parámetros:**

| Parámetro | Categoría | Descripción |
|---|---|---|
| -path | Obligatorio | Ruta completa del directorio a crear. |
| -p | Opcional | Crea los directorios padre que no existan. No recibe valor. |

Valida que el directorio padre exista, Asigna un inodo libre configurado como carpeta, asigna un FolderBlock con las entradas iniciales, Agrega la entrada en el directorio padre. Actualiza bitmaps y SuperBlock.

---

### 3.17 REP

Genera reportes visuales del estado del sistema de archivos. Si la carpeta destino no existe, se crea automáticamente.

**Parámetros:**

| Parámetro | Categoría | Descripción |
|---|---|---|
| -name | Obligatorio | Tipo de reporte. Ver tabla de reportes abajo. |
| -path | Obligatorio | Ruta y nombre del archivo de salida. El sistema siempre agrega la extensión .html. |
| -id | Obligatorio | ID de la partición sobre la que se genera el reporte. |
| -path_file_ls | Opcional | Para reportes file y ls: ruta del archivo/carpeta a analizar. |

**Reportes disponibles:**

| Nombre | Descripción | Requiere -path_file_ls |
|---|---|---|
| mbr | Tablas con toda la información del MBR y EBRs del disco | No |
| disk | Diagrama de distribución del disco con porcentajes de espacio | No |
| sb | Tabla con los campos del SuperBlock de la partición | No |
| inode | Tabla de todos los inodos utilizados (i_uid, i_gid, i_s, permisos, apuntadores) | No |
| block | Tabla de todos los bloques utilizados (carpeta, archivo y apuntador) | No |
| bm_inode | Bitmap de inodos en texto plano, 20 bits por línea | No |
| bm_block | Bitmap de bloques en texto plano, 20 bits por línea | No |
| tree| Árbol completo del sistema de archivos: inodos y bloques enlazados en layout horizontal | No |
| file | Nombre y contenido completo del archivo especificado | Sí (archivo) |
| ls | Tabla con listado del directorio: permisos, propietario, grupo, fechas, tipo | Sí (carpeta) |

---

## Flujo completo 

EL ciclo completo de uso de la aplicación:

```bash
# 1. Crear disco de 10 MB
mkdisk -size=10 -unit=M -path=/home/discos/Disco1.mia

# 2. Crear partición primaria de 8 MB
fdisk -size=8 -unit=M -path=/home/discos/Disco1.mia -name=Part1

# 3. Montar la partición
mount -path=/home/discos/Disco1.mia -name=Part1
# → ID generado: 34A1 (últimos dos dígitos carnet + número + letra)

# 4. Formatear con EXT2
mkfs -id=341A

# 5. Iniciar sesión
login -user=root -pass=123 -id=341A

# 6. Crear estructura de directorios
mkdir -p -path=/home/user/documentos

# 7. Crear un archivo
mkfile -path=/home/user/documentos/tarea.txt -size=200

# 8. Verificar contenido
cat -file1=/home/user/documentos/tarea.txt

# 9. Crear usuario y grupo
mkgrp -name=alumnos
mkusr -user=pedro -pass=pass123 -grp=alumnos

# 10. Generar reportes
rep -id=341A -path=/home/reportes/mbr.html -name=mbr
rep -id=341A -path=/home/reportes/tree.html -name=tree
rep -id=341A -path=/home/reportes/ls.html -path_file_ls=/home/user/documentos -name=ls

# 11. Cerrar sesión
logout
```

---

