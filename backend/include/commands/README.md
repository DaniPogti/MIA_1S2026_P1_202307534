# Directorio de Comandos

Este directorio contiene la clase base `Command` y las implementaciones de todos los comandos del sistema.

## Estructura

```
commands/
├── Command.h              ← Clase abstracta base Completado
└── CommandExample.h       ← Ejemplo de uso (Solo referencia)
```

## Cómo funciona

### Clase Base: Command

Todos los comandos heredan de `Command` y deben implementar:

```cpp
class MiComando : public Command {
public:
    std::string getName() const override {
        return "micomando";
    }
    
    void execute() override {
        // Lógica del comando aquí
    }
};
```

### Métodos disponibles:

| Método | Descripción |
|--------|-------------|
| `execute()` | Ejecuta el comando (abstracto) |
| `getName()` | Retorna el nombre del comando (abstracto) |
| `setParameters()` | Establece los parámetros del comando |
| `getParameter(key)` | Obtiene un parámetro específico |
| `hasParameter(key)` | Verifica si existe un parámetro |
| `validateRequiredParameters()` | Valida parámetros obligatorios |

## Comandos a implementar (DÍA 2-3)

### Administración de Discos:
- [ ] Mkdisk.h + Mkdisk.cpp
- [ ] Rmdisk.h + Rmdisk.cpp
- [ ] Fdisk.h + Fdisk.cpp
- [ ] Mount.h + Mount.cpp
- [ ] Mounted.h + Mounted.cpp

### Sistema de Archivos:
- [ ] Mkfs.h + Mkfs.cpp
- [ ] Login.h + Login.cpp
- [ ] Logout.h + Logout.cpp
- [ ] Mkgrp.h + Mkgrp.cpp
- [ ] Rmgrp.h + Rmgrp.cpp
- [ ] Mkusr.h + Mkusr.cpp
- [ ] Rmusr.h + Rmusr.cpp
- [ ] Chgrp.h + Chgrp.cpp

### Archivos y Carpetas:
- [ ] Mkfile.h + Mkfile.cpp
- [ ] Mkdir.h + Mkdir.cpp
- [ ] Cat.h + Cat.cpp

### Reportes:
- [ ] Rep.h + Rep.cpp

## Ejemplo de uso en main.cpp (futuro)

```cpp
#include "commands/Mkdisk.h"

// En executeCommand():
if (cmd == "mkdisk") {
    Mkdisk* mkdisk = new Mkdisk();
    mkdisk->setParameters(Parser::getParameters());
    mkdisk->execute();
    delete mkdisk;
}
```

## Estado actual

**DÍA 1:** Clase base creada
**DÍA 2-3:** Implementación de comandos
