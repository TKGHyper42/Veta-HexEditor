# Veta-HexEditor

Editor hexadecimal nativo para Windows 11 x64. Permite trabajar sobre archivos grandes con offsets de 64 bits, comparar dos archivos lado a lado y editar un valor desde el inspector sin perder su ubicación en los datos.

## Ejecutar

Extrae el paquete **Veta-0.3.1-windows-x64.zip** en una carpeta con permiso de escritura y abre **Veta.exe**. El programa usa Win32, Direct2D y DirectWrite y funciona sin conexión. [Guía de uso](QUICKSTART.md)

![Comparación de dos archivos de ejemplo](docs/comparacion.png)

## Herramientas

| Área | Funciones |
|---|---|
| Edición | Pestañas, selección por rango, hexadecimal y ASCII, inserción y sobrescritura, portapapeles, relleno, marcadores, historial y deshacer/rehacer |
| Búsqueda | Bytes con comodines por nibble, texto UTF-8, enteros, búsqueda en ambas direcciones y reemplazo global |
| Comparación | Archivos completos o regiones con offsets independientes. F7 y Mayús+F7 recorren las diferencias |
| Inspector | Enteros de 8 a 64 bits, incluido 24; flotantes 16/32/64, ASCII, UTF-16, LEB128, timestamps Unix y GUID. Orden de bytes seleccionable y edición por tipo |
| Análisis | Histograma de bytes, entropía de Shannon, extracción ASCII y UTF-16, identificación de ocho firmas |
| Integridad | CRC-16/ARC, CRC-32, CRC-32C, Adler-32, MD5, SHA-1, SHA-256 y SHA-512 |
| Formatos | Binario, Intel HEX, Motorola S-Record, hexadecimal, Base64 y arrays de C, C++, C#, Python, Rust y Java |
| Archivos y dispositivos | División y combinación, edición de imágenes como archivos, instantáneas de solo lectura de discos y de procesos autorizados, exportación de volcados |
| Apariencia | Inspector acoplable o flotante, cuatro paletas incluidas, seguimiento de Windows y biblioteca de temas personalizables |

## Temas

Abre **Ver → Temas de interfaz**. Selecciona una paleta, cambia cualquiera de sus nueve colores y usa **Guardar tema** para conservarla con un nombre. **Aplicar y guardar** restaura esa apariencia al volver a abrir Veta. Los archivos .vtheme de la subcarpeta themes son portables entre instalaciones.

![Editor de temas](docs/temas.png)

## Compilar y probar

Se requiere un compilador x64 C++20 de MinGW-w64 UCRT64 con windres y PowerShell. El icono está incluido. El script genera una nueva carpeta de compilación por ejecución.

~~~powershell
.\build.ps1 -Tests -GuiFixture -ToolchainBin 'C:\msys64\ucrt64\bin'
~~~

La última línea contiene la ruta de Veta.exe. En un escritorio interactivo, Python con Pillow permite ejecutar los dos recorridos de interfaz sobre esa compilación.

~~~powershell
python -B -I tests\visual.py "<compilación>\Veta.exe"
python -B -I tests\gui_flow.py "<compilación>\fixture-ui.exe"
.\package.ps1 -Executable "<compilación>\Veta.exe"
~~~

Para probar además el portapapeles entre procesos, añade --clipboard a gui_flow.py. Esa opción reemplaza el contenido del portapapeles interactivo con datos de prueba.

El paquete contiene la Release, la guía y los avisos de sus bibliotecas de ejecución. El script genera también una suma SHA-256 para el ZIP. [Resultados de validación](docs/VALIDACION.md) · [Arquitectura y límites](docs/ARQUITECTURA.md)

Arrastra archivos sobre la ventana principal para abrirlos en pestañas. Herramientas → Modo administrador permite solicitar elevación mediante UAC. [Guía de uso](QUICKSTART.md)
