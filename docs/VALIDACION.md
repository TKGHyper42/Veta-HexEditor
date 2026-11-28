# Validación de Veta 0.3.0

Compilación nativa x64 en Windows 11 con MinGW-w64 UCRT64, usando el árbol destinado a distribución. El binario del ZIP se comparó mediante SHA-256 con el ejecutable de producción ensayado.

| Ensayo | Resultado |
|---|---|
| Núcleo | 89 comprobaciones aprobadas, incluidos 8 vectores de checksum y hash y la ida y vuelta de 10 representaciones textuales |
| Archivos grandes | Centinela leído al final de 128 GiB + 17 B lógicos. La imagen dispersa ocupó 64 KiB físicos. Apertura y primera lectura en 29,15 ms; 2.048 lecturas repartidas en 193,57 ms |
| Búsqueda sobre archivo denso | Coincidencia al final de 64 MiB en 302,06 ms; caché del sistema habilitada |
| Guardado | Reemplazo verificado desde la interfaz y relectura de la copia del original. Casos simulados de fallo del temporal, reemplazo externo y aparición de un destino nuevo |
| Portapapeles | Cortar en el editor y leer los bytes como texto en otro proceso. Pegar texto hexadecimal externo con byte nulo, volver a copiar y verificarlo desde el proceso externo |
| Dividir y combinar | Se verificó cada una de tres partes, incluida una última más corta. El archivo recombinado coincidió byte por byte con el original |
| Comparación y reemplazo | Marcado de diferencias en paralelo, navegación en dos direcciones, extremos desiguales, sustitución global y cancelación |
| Inspector y cadenas | Pruebas de lectura y escritura por tipo y orden de bytes. Cadenas con acentos, griego, CJK y pares sustitutos |
| Disco físico | Denegación del disco protegido. Lectura positiva con autorización y elevación de un sector de 512 bytes de otra unidad USB. Se verificó la longitud sin conservar el contenido |
| Memoria | Se verificó un volcado de una región conocida de otro proceso de prueba, incluido un byte nulo |
| Temas | Cuatro paletas incluidas, validación de nombres y colores, persistencia de temas con nombre, aislamiento de archivos dañados y sustitución con copia de seguridad. Desde la UI se creó una paleta, se aplicó y se comprobó el color de fondo después de reiniciar |
| Presentación | 38 vistas oscuras de menús, diálogos y paneles. Se ejercitó la ventana a 96, 120 y 144 DPI mediante mensajes sintéticos |
| Rendimiento de ventana | 59,6 cuadros/s en 140 desplazamientos de la imagen dispersa incluyendo espera de DWM. Media de 16,76 ms, p95 de 18,00 ms. Repintado sin barrera de composición por cuadro de 8,60 ms de media |
| Inicio | 210,1 ms desde el retorno de creación del proceso hasta observar la ventana visible |

Los resultados de rendimiento corresponden a una ejecución en el equipo de prueba. El ensayo gráfico de archivos usa un ejecutable de prueba con el mismo código de ventana y nombres sintéticos habilitados. Las capturas de los 38 estados oscuros se obtuvieron con el ejecutable de producción. La resolución y el escalado de todos los dispositivos físicos posibles quedan fuera de esta medición.

[Colección de vistas oscuras](vistas-oscuras.png) · [Tema personalizado en el editor](tema-aplicado.png)

## Actualización 0.3.1

Se aprobaron las 89 comprobaciones del núcleo. Dos lanzamientos concurrentes entregaron sus rutas a la primera ventana. El arranque sin argumentos conservó el número de pestañas. Una prueba Win32 envió un HDROP Unicode de dos archivos por la misma entrada que usa el Explorador y verificó dos pestañas adicionales en la misma ventana. Una prueba interactiva con UAC verificó el token elevado y la reapertura de tres archivos sintéticos.
