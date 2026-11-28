# Veta · Guía de uso

Extrae el ZIP completo en una carpeta de tu usuario y abre **Veta.exe**. Las preferencias y los temas personalizados se guardan junto al ejecutable. Se requiere una ubicación con permiso de escritura para persistirlos.

| Acción | Cómo se usa |
|---|---|
| Abrir o crear | Ctrl+O o Ctrl+N. Archivo también ofrece apertura de solo lectura |
| Editar bytes | Escribe dos dígitos por byte. Tab alterna hexadecimal y ASCII; Insert cambia entre sobrescribir e insertar |
| Seleccionar | Arrastra en la cuadrícula, usa Mayús con las flechas o introduce offset y longitud en Edición → Seleccionar rango |
| Buscar | Ctrl+F acepta bytes y comodines por nibble. F3 y Mayús+F3 recorren coincidencias. Ctrl+H reemplaza todas en una sola revisión |
| Comparar | Análisis → Comparar con archivo o Comparar regiones. F7 y Mayús+F7 recorren los bytes distintos |
| Interpretar | Haz doble clic en la fila del inspector para editar su tipo. Pulsa el orden de bytes para alternar endian |
| Personalizar | Ver → Temas de interfaz. Elige Veta oscuro, Veta claro, Azul noche, Papel o Windows. Edita los nueve colores RRGGBB y revisa las muestras. Escribe un nombre y pulsa Guardar tema para añadirlo a tu colección. Aplicar y guardar activa la selección también en el siguiente inicio |
| Compartir un tema | Copia su archivo .vtheme desde la subcarpeta themes a la misma subcarpeta en otra instalación y vuelve a abrir el editor de temas |
| Analizar y convertir | Los menús Archivo y Análisis incluyen representaciones en texto, hashes, checksums, frecuencias, entropía, firmas y extracción de cadenas |
| Dividir o combinar | Herramientas → Dividir pide el tamaño decimal de las partes y el prefijo. Combinar recibe las rutas en orden separadas por la barra vertical |
| Leer un disco | Herramientas → Leer región de disco físico pide número de disco decimal, offset y longitud hexadecimales alineados al sector. Windows puede exigir elevación. Los destinos protegidos o de topología desconocida se rechazan |
| Leer memoria | Introduce un PID de tu sesión y usuario y un intervalo legible. Confirma el nombre del proceso y el rango. Guardar como exporta la instantánea |
| Guardar | Ctrl+S. Las copias opcionales se activan en Herramientas. Si el origen cambió externamente, usa Guardar como para guardar con otro nombre |

Las instantáneas físicas y de proceso están limitadas a 4 MiB por lectura. El inspector trabaja sobre los bytes disponibles a partir del cursor. La columna de texto de la cuadrícula representa ASCII; la extracción de cadenas también interpreta UTF-16LE y UTF-16BE. Si el archivo o el disco pertenece al almacenamiento protegido, Veta rechaza la apertura.


## Una ventana, varios archivos

Puedes arrastrar uno o varios archivos desde el Explorador y soltarlos sobre la ventana principal. Cada ruta aceptada abre una pestaña. Si vuelves a ejecutar Veta, se activa la ventana existente. Los archivos indicados en esa segunda ejecución se envían a esa ventana. Los archivos recibidos mientras hay un diálogo u operación en curso se procesan cuando el editor vuelve a estar disponible.

Herramientas → Modo administrador vuelve a iniciar la sesión con UAC y reabre los archivos guardados, conservando el atributo de solo lectura de cada pestaña. Guarda primero los cambios y las instantáneas que quieras conservar. Al reiniciar se restablecen las posiciones de navegación y los marcadores de sesión. Si cancelas UAC, la sesión actual sigue abierta. La barra de título indica si Veta está elevada. Cuando está elevada, Veta pide confirmación al recibir cada archivo desde otra ventana. El acceso sigue sujeto a los permisos de Windows y al bloqueo del almacenamiento protegido.
