# Arquitectura

El programa es nativo x64 y usa Win32, Direct2D y DirectWrite. La cuadrícula dibuja las filas visibles y reutiliza composiciones de texto. Cada archivo original se abre para lectura y se accede mediante ventanas de memoria mapeada de 4 MiB. Las posiciones y los tamaños del documento se almacenan en 64 bits y se validan antes de operar.

El documento combina segmentos del original con búferes de bytes editados. Las revisiones comparten contenido. Deshacer y rehacer cambian la instantánea activa; guardar y reabrir establece una nueva base. La memoria necesaria depende del volumen y la fragmentación de las modificaciones. Búsqueda, comparación, conversión, guardado y análisis usan un trabajador. Los resultados se devuelven al hilo de la ventana.

Al guardar se escribe y vacía un archivo temporal junto al destino. Para un nombre nuevo se publica sin reemplazar un archivo aparecido entretanto. Para uno existente se comprueba su identidad antes de usar ReplaceFileW. Windows conserva un breve intervalo entre la comprobación del nombre y el reemplazo. Los temporales se conservan cuando falla la publicación. Las copias opcionales retienen la versión anterior.

La comprobación de acceso cubre tanto los archivos del volumen protegido como el disco físico que lo contiene. Comprueba los metadatos del almacenamiento y la identidad del dispositivo. Una topología ambigua se rechaza. La lectura física abre el dispositivo con GENERIC_READ. Para procesos se solicita consulta limitada y lectura de memoria, y se comprueban la sesión, el propietario y el rango. El usuario confirma el destino antes de leer y obtiene una instantánea sin escritura en el origen.

## Límites de las herramientas

| Operación | Alcance |
|---|---|
| Portapapeles | Hasta 16 MiB por selección; formato binario propio y CF_UNICODETEXT para intercambiar texto hexadecimal |
| Relleno | Hasta 64 MiB por operación |
| Conversión textual | Exportación de una selección de hasta 16 MiB; importación de hasta 32 MiB de representación. La reconstrucción de direcciones dispersas se limita a 64 MiB |
| Extracción de cadenas | Hasta 2.000 candidatos por ejecución. ASCII y UTF-16 en ambos órdenes y alineamientos. Vista previa de hasta 180 puntos por cadena |
| Comparación | Compara posiciones equivalentes, con bases independientes en regiones. Una inserción desplaza las comparaciones posteriores |
| Instantáneas | Hasta 4 MiB por solicitud. En disco se exige alineación a sector y en memoria un rango legible |
| Temas | Nueve colores por paleta, preajustes incluidos, seguimiento del sistema y archivos .vtheme por nombre |
| Datos de aplicación | Veta.ini y la biblioteca themes se guardan junto al ejecutable por acciones explícitas en la interfaz |

El ejecutable de pruebas fixture-ui.exe permite nombres de archivos sintéticos en su subdirectorio de compilación. El paquete descargable sólo contiene el ejecutable de producción.
