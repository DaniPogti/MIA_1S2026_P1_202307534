# ExtreamFS Frontend

Frontend en React para el sistema de archivos EXT2 simulado.

## 🚀 Instalación

```bash
# Instalar dependencias
npm install
```

## 💻 Ejecución

```bash
# Iniciar servidor de desarrollo
npm start
```

La aplicación se abrirá en [http://localhost:3000](http://localhost:3000)

## 📦 Build para Producción

```bash
# Crear build optimizado
npm run build
```

## 🎨 Características

- ✅ Área de entrada de comandos
- ✅ Carga de scripts .smia
- ✅ Área de salida con colores
- ✅ Ejecución de comandos
- ✅ Interfaz moderna y responsive
- ✅ Soporte para comentarios (#)

## 🔗 Comunicación con Backend

El frontend se comunica con el backend C++ a través de la API REST en el puerto 8080.

Archivo de configuración: `src/services/api.js`

## 📝 Uso

1. Escribe comandos en el área de entrada o carga un archivo .smia
2. Haz clic en "Ejecutar Comandos"
3. Ve los resultados en el área de salida

### Ejemplos de comandos:

```bash
# Crear disco
mkdisk -size=3000 -unit=K -path=/home/Disco1.mia

# Crear partición
fdisk -size=300 -path=/home/Disco1.mia -name=Particion1

# Montar partición
mount -path=/home/Disco1.mia -name=Particion1
```

## 🛠️ Tecnologías

- React 18
- Axios
- CSS3
