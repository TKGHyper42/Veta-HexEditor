<div align="center">

# Veta Hex Editor

**Edición binaria de precisión para Windows.**  
*Precision binary editing for Windows.*

![Version](https://img.shields.io/badge/version-0.3.2-8B2942?style=flat-square)
![Platform](https://img.shields.io/badge/Windows-11%20x64-444444?style=flat-square)
![Language](https://img.shields.io/badge/C%2B%2B-20-444444?style=flat-square)
![Graphics](https://img.shields.io/badge/Direct2D%20%7C%20DirectWrite-native-B99A55?style=flat-square)

[Descargas / Downloads](https://github.com/TKGHyper42/Veta-HexEditor/releases) · [Guía de uso](QUICKSTART.md) · [Arquitectura](docs/ARQUITECTURA.md) · [Validación](docs/VALIDACION.md)

[Español](#español) · [English](#english)

</div>

![Veta: comparación hexadecimal de dos archivos](docs/comparacion.png)

---

## Español

Veta es un editor hexadecimal nativo x64 diseñado para inspeccionar, modificar y comparar datos binarios con precisión. Su núcleo en C++20 utiliza posiciones de 64 bits, ventanas de memoria mapeada y revisiones que comparten contenido para trabajar con archivos grandes sin cargarlos por completo en RAM.

Está pensado para desarrollo de software, análisis de formatos binarios, electrónica, firmware e ingeniería inversa autorizada. Funciona sin conexión.

### Características

| Módulo | Capacidades |
| :--- | :--- |
| **Editor hexadecimal** | Pestañas, hexadecimal y ASCII, selección por rango, inserción y sobrescritura, relleno, marcadores, portapapeles, historial y deshacer/rehacer. |
| **Búsqueda y reemplazo** | Patrones hexadecimales con comodines por nibble, texto UTF-8, enteros, navegación bidireccional y reemplazo global. |
| **Comparación binaria** | Vista lado a lado de archivos o regiones con offsets independientes y navegación entre diferencias. |
| **Inspector de datos** | Enteros de 8, 16, 24, 32 y 64 bits; Float16/32/64, ASCII, UTF-16, LEB128, Unix UTC y GUID. Interpretación little-endian y big-endian; edición por tipo. |
| **Análisis** | Distribución de bytes, entropía de Shannon, extracción de cadenas ASCII/UTF-16 e identificación de ocho firmas de archivo. |
| **Integridad** | CRC-16/ARC, CRC-32, CRC-32C, Adler-32, MD5, SHA-1, SHA-256 y SHA-512. |
| **Importación y exportación** | Hexadecimal, Base64, Intel HEX, Motorola S-Record y arrays de C, C++, C#, Python, Rust y Java. |
| **Archivos y dispositivos** | División y combinación de archivos, edición de imágenes binarias e instantáneas de solo lectura de discos y procesos autorizados. |
| **Personalización** | Inspector acoplable o flotante, cuatro paletas incluidas, seguimiento del tema de Windows y biblioteca de temas propios. |

### Descargar y ejecutar

1. Abre la sección [Releases](https://github.com/TKGHyper42/Veta-HexEditor/releases).
2. Si está disponible, descarga **`Veta-0.3.2-windows-x64.zip`**. Si la release aún no se ha publicado, compila desde el código fuente siguiendo las instrucciones de abajo.
3. Extrae el ZIP completo en una carpeta con permiso de escritura y ejecuta **`Veta.exe`**.

**Requisitos:** Windows 11 x64. No requiere conexión a Internet. Las preferencias y temas se guardan junto al ejecutable, por lo que se recomienda una carpeta de usuario.

Si se proporciona el archivo `.sha256` del paquete, comprueba su integridad con PowerShell:

```powershell
Get-FileHash .\Veta-0.3.2-windows-x64.zip -Algorithm SHA256
```

Compara el resultado con la suma distribuida. SHA-256 verifica la integridad; por sí solo no acredita la identidad del distribuidor.

### Atajos esenciales

| Atajo | Acción | Atajo | Acción |
| :--- | :--- | :--- | :--- |
| Ctrl + O | Abrir | Ctrl + N | Nuevo |
| Ctrl + S | Guardar | Ctrl + W | Cerrar pestaña |
| Ctrl + Z / Y | Deshacer / rehacer | Insert | Insertar / sobrescribir |
| Ctrl + F | Buscar | Ctrl + H | Reemplazar todas |
| F3 / Mayús + F3 | Coincidencias | F7 / Mayús + F7 | Diferencias |
| Ctrl + G | Ir a offset | Ctrl + B | Alternar marcador |
| Tab | Hexadecimal / ASCII | Ctrl + C / V / X | Copiar / pegar / cortar |

Puedes arrastrar archivos desde el Explorador a la ventana principal. Las nuevas ejecuciones envían sus rutas a la instancia existente.

### Una interfaz a tu medida

Personaliza los nueve colores de la interfaz, aplica una de las cuatro paletas incluidas o sigue el tema de Windows. Guarda y comparte tus propias paletas mediante archivos `.vtheme`.

![Editor de temas de Veta](docs/temas.png)

Abre **Ver → Temas de interfaz** para comenzar.

### Arquitectura y rendimiento

- **Núcleo:** C++20, offsets de 64 bits y revisiones basadas en segmentos del original y bloques editados.
- **E/S:** ventanas de memoria mapeada de 4 MiB; guardado mediante archivo temporal y reemplazo del destino.
- **Interfaz:** Win32, Direct2D y DirectWrite; renderizado de las filas visibles.
- **Trabajo en segundo plano:** búsqueda, comparación, guardado, conversión y análisis.

| Prueba documentada | Resultado |
| :--- | :--- |
| Núcleo (0.3.1) | 89 comprobaciones aprobadas |
| Lectura de archivo disperso (0.3.0) | 128 GiB + 17 B lógicos |
| Desplazamiento (0.3.0) | 59,6 FPS en el equipo de prueba |
| Inicio (0.3.0) | 210,1 ms hasta ventana visible |

Estos son resultados históricos de las versiones indicadas, no mediciones nuevas de 0.3.2 ni garantías de rendimiento en otros equipos. Consulta la [validación completa](docs/VALIDACION.md).

### Alcance y límites actuales

| Operación | Límite |
| :--- | :--- |
| Portapapeles | 16 MiB por selección |
| Relleno | 64 MiB por operación |
| Conversión textual | Exportación: 16 MiB; entrada de representación: 32 MiB |
| Reconstrucción de imágenes dispersas de texto | 64 MiB |
| Extracción de cadenas | 2.000 candidatos por ejecución |
| Instantáneas de disco o memoria | 4 MiB por lectura |

La comparación se realiza por posición, no mediante realineación automática tras inserciones. El guardado de archivos grandes puede requerir espacio adicional para el temporal. Las instantáneas no modifican el disco ni la memoria de origen y están sujetas a permisos y restricciones de seguridad. La versión actual también aplica una política fija de volumen protegido (`P:`) y restringe determinadas rutas y topologías de almacenamiento.

Activa las copias de seguridad al trabajar con archivos importantes. Utiliza MD5 y SHA-1 solo para compatibilidad o comprobaciones no criptográficas.

---

## English

Veta is a native x64 hex editor for Windows, built for precise binary inspection, editing and comparison. Its C++20 core uses 64-bit offsets, memory-mapped windows and shared document revisions to handle large files without loading them entirely into RAM.

### Features

| Module | Capabilities |
| :--- | :--- |
| **Hex editor** | Tabs, hex/ASCII editing, insert/overwrite, range selection, fill, bookmarks, clipboard and undo/redo. |
| **Search** | Nibble wildcards, UTF-8 text, integer search, bidirectional navigation and global replacement. |
| **Binary comparison** | Side-by-side file or region comparison with independent offsets. |
| **Data inspector** | Signed and unsigned integers, 16/32/64-bit floats, ASCII, UTF-16, LEB128, Unix UTC and GUID; selectable endianness and typed editing. |
| **Analysis and integrity** | Byte histogram, Shannon entropy, string extraction, eight file signatures, CRC, Adler-32 and MD5/SHA hashes. |
| **Formats** | Hex, Base64, Intel HEX, Motorola S-Record and C, C++, C#, Python, Rust and Java arrays. |
| **Tools** | File splitting/joining and read-only disk and authorized process snapshots. |
| **Appearance** | Docked/floating inspector, four built-in palettes, Windows theme tracking and shareable custom themes. |

### Getting started

Download the ZIP from [Releases](https://github.com/TKGHyper42/Veta-HexEditor/releases) when published, extract the entire archive into a writable user folder and run `Veta.exe`. If no release is available, build from source using the instructions below. Windows 11 x64 is required. The application runs offline; its settings and themes are stored alongside the executable.

The current version compares bytes by position, limits clipboard operations to 16 MiB, fill to 64 MiB and disk/process snapshots to 4 MiB. It also enforces a fixed protected-volume policy (`P:`) and restricts some paths and storage topologies. Snapshots are read-only at the source. Historical benchmarks are listed in the Spanish section and the [validation document](docs/VALIDACION.md).

Enable optional backups before modifying important files. MD5 and SHA-1 are provided for compatibility, not modern cryptographic security.

---

## Compilación / Build

**Toolchain:** MinGW-w64 UCRT64 (x64), C++20, `windres` and PowerShell. Python with Pillow is needed for visual tests and icon generation if the icon is missing.

From the repository root / Desde la raíz del repositorio:

```powershell
.\build.ps1 -Tests -GuiFixture -ToolchainBin 'C:\msys64\ucrt64\bin'
```

El script crea una carpeta nueva en `build/`, ejecuta las pruebas del núcleo y muestra la ruta de `Veta.exe`. / The script creates a fresh build folder, runs core tests and prints the executable path.

### Pruebas de interfaz / GUI tests

Run from an interactive Windows desktop / Ejecuta desde un escritorio interactivo:

```powershell
python -B -I tests\visual.py "<build>\Veta.exe"
python -B -I tests\gui_flow.py "<build>\fixture-ui.exe"
```

Sustituye `<build>` por la carpeta generada. / Replace `<build>` with the generated directory.

The optional `--clipboard` flag for `gui_flow.py` replaces the interactive clipboard contents with test data. / La opción `--clipboard` reemplaza el contenido del portapapeles durante la prueba.

### Empaquetado / Packaging

```powershell
.\package.ps1 -Executable "<build>\Veta.exe"
```

Genera un ZIP versionado con el ejecutable, guía de uso, avisos de terceros y una suma SHA-256. / Generates a versioned ZIP with the executable, user guide, third-party notices and SHA-256 checksum.

### Estructura / Project layout

```text
src/          Native editor, binary engine and UI
tests/        Core and GUI validation
assets/       Application icon and Windows resources
docs/         Architecture, validation and screenshots
third-party/  Runtime library notices
build.ps1     Build entry point
package.ps1   Distribution packaging
```

### Documentación / Documentation

- [Guía de uso / User guide](QUICKSTART.md)
- [Arquitectura y límites / Architecture and limits](docs/ARQUITECTURA.md)
- [Resultados de validación / Validation results](docs/VALIDACION.md)

<div align="center">

**Veta Hex Editor** · C++20 · Win32 · Direct2D · DirectWrite

</div>
