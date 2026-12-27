# AstroTrails para PixInsight

[English](README.md) · [Guía técnica](docs/native-detection.md) · [Compilación y distribución](docs/release.md) · [MIT](LICENSE)

El apilado borra los satélites y aviones que cruzaron tus tomas. AstroTrails los busca en las tomas registradas y los devuelve a tu foto terminada, con su color real y su brillo relativo.

![Pléyades con treinta trazas recuperadas](docs/images/m45-trails.jpg)

Un avión sobre las Pléyades. La línea continua es su luz roja. Los tramos blancos son sus destellos.

![Detalle de la traza de un avión con luz roja y destellos blancos](docs/images/m45-aircraft.jpg)

## Módulo nativo 0.8.0

Módulo C++ experimental para PixInsight 1.9.6 en Mac con Apple Silicon y macOS 14 o posterior. Funciona sin conexión y nunca modifica tus archivos ni las imágenes abiertas.

1. En **Process → AstroTrails → AstroTrails**, elige una carpeta de tomas lineales registradas. Pulsa **Detectar trazas** y luego **Validar a resolución completa**.
2. Revisa las candidatas en verde o RGB y acepta las que quieras. Guarda una sesión para continuar después. El CSV exporta las mediciones y decisiones.
3. Elige la foto estirada y su integración lineal. Crea el montaje, la capa de trazas y una máscara editable en vistas nuevas. Guárdalos por separado.

![Panel de AstroTrails con la traza de un avión en revisión](docs/images/panel-es.jpg)

Cada montaje usa trazas de un solo objeto, filtro y tiempo de exposición. Para añadir otro tiempo, usa el primer montaje como foto procesada y repite con la integración correspondiente.

### Instalación

PixInsight solo carga módulos firmados por un desarrollador certificado o por el titular de la licencia de ese ordenador. La descarga firmada se publicará en [Releases](https://github.com/Vasallo94/AstroTrails/releases) cuando se complete la certificación. Hasta entonces puedes [compilar el módulo](docs/release.md) y firmarlo con tu identidad local.

Con un paquete firmado:

1. Descomprímelo en una carpeta permanente. Mantén juntos `AstroTrails-pxm.dylib` y `AstroTrails-pxm.xsgn`.
2. En PixInsight abre **Process → Modules → Install Modules**, elige la carpeta, pulsa **Search** y después **Install**.

Para actualizar, desactiva la versión anterior en **Process → Modules → Manage Modules**, reinicia PixInsight e instala la nueva. Guarda antes tu trabajo.

Para desinstalarlo, selecciona AstroTrails en **Process → Modules → Manage Modules** y borra después la carpeta.

### Conviene saber

- Las trazas deben ser rectas y medir al menos 300 px. Cada grupo necesita tres tomas o más.
- El color requiere tomas, integración y foto en RGB. Con cualquier entrada mono, la capa sale en gris.
- La foto procesada puede estar desplazada hasta 16 px por eje o girada 180°. Alinea antes cualquier otra versión.
- El brillo sigue una curva comprimida. La reconstrucción es ilustrativa y no sirve para fotometría ni astrometría.
- El módulo solo escribe las sesiones y los CSV que guardas, donde tú elijas. No se conecta a la red ni abre otros programas.

Probado con tres objetos y cámara en color de un solo observador. Se agradecen pruebas con otras cámaras, datos mono y escalas en [Issues](https://github.com/Vasallo94/AstroTrails/issues). Indica las versiones de PixInsight y macOS, el tamaño de imagen y el mensaje mostrado. Elimina rutas privadas y ubicaciones.

Este producto se basa en software del proyecto PixInsight, desarrollado por Pleiades Astrophoto y sus colaboradores (https://pixinsight.com/). AstroTrails es un proyecto independiente. Consulta los [avisos de terceros](THIRD_PARTY_NOTICES.txt).

## Script anterior Trazas

[English](README.md) · [Versiones del script](https://github.com/Vasallo94/AstroTrails/releases) · [Licencia MIT](LICENSE)

Recupera las trazas que el apilado eliminó. Marca el recorrido de un objeto en una toma registrada y superponlo a tu foto de cielo profundo. Puedes combinar varias exposiciones y revisar los huecos reconstruidos sin modificar los originales.

**5.2.0 beta 1** · Script PJSR para PixInsight 1.9.6 con V8. Probado en macOS ARM64. Queda por comprobar en otros sistemas. Funciona sin módulos externos, catálogos ni conexión a internet.

## Primer montaje

Descomprime el ZIP y conserva la carpeta `lib/` junto a `Trazas.js`. En PixInsight, abre **Script → Execute Script File…** y selecciona `Trazas.js`. Elige **Español** arriba a la derecha.

| Entrada | Qué elegir |
| --- | --- |
| Imagen procesada | La edición estirada antes de recortar o cambiar el tamaño |
| Integración lineal | El apilado donde el rechazo ha eliminado la traza |
| Toma registrada | Una exposición lineal calibrada y alineada en la que se vea el paso |

Usa XISF, FITS o TIFF con una imagen por archivo, en mono o RGB sin alfa y con el mosaico de color ya revelado. Las tres imágenes deben tener las mismas dimensiones y escala espacial. Las dos lineales deben coincidir en registro y tener niveles comparables. El análisis usa el canal verde en RGB y el único canal en mono.

1. Pulsa **Marcar en imagen**. La vista general muestra las diferencias positivas entre la toma y la integración. Pulsa cerca de un extremo y afina en el centro de la traza a 1:1. Repite con el otro extremo. También puedes introducir cuatro coordenadas, por ejemplo `120 350 1650 720`. El origen es la esquina superior izquierda y empieza en cero.
2. Pulsa **Añadir traza**. Cambia la toma o la integración si procede y repite. **Editar** devuelve la fila al formulario. **Crear** incluye las coordenadas que queden escritas. La lista se conserva sólo durante esa ejecución.
3. Empieza con los desplazamientos a cero. Si la base está desplazada, ΔX mueve a la derecha y ΔY hacia abajo en píxeles enteros antes del giro opcional de 180°. Otras transformaciones requieren alinear previamente las imágenes.
4. Pulsa **Crear** y revisa las tres vistas nuevas a tamaño real. Son de 32 bits en coma flotante. Guarda por separado las que quieras conservar.

| Vista | Contenido |
| --- | --- |
| Montaje | Mezcla por pantalla sobre la foto con la opacidad elegida |
| Trazas | Capa gris antes de ajustar la opacidad. En los cruces se conserva la señal más brillante |
| Puentes | Brillo de los huecos unidos explícitamente en el perfil que prevalece, cero en el resto |

Las vistas nuevas no heredan los metadatos, la solución astrométrica ni el perfil ICC original. Activa **Asignar sRGB** sólo si la base ya está codificada en sRGB. Esta opción asigna el perfil sin convertir los colores.

## Cómo elegir el modo

- **Traza individual (5.1)**. El modo inicial mide centro, brillo y anchura cada 3 px sobre un perfil suavizado. Busca al menos 100 px de traza clara. **Unir huecos cortos** admite nodos compatibles separados hasta 84 px. Desactívalo si hay destellos. La máscara sólo señala los puentes explícitos entre nodos separados más de 12 px. El resto del perfil también se reconstruye.
- **Rama independiente (5.2)**. Marca cada línea próxima por separado. Empieza con radio de 4 px y pico 0 para estimarlo automáticamente. Reduce el radio si se cuela la otra línea. Para un residuo de 0,002 introduce 2000. Este modo no une huecos explícitamente.
- **Si falta una traza**, revisa el registro, la escala de brillo y los extremos. La consola informa por orden de lista. Las trazas débiles, anchas, cortas, curvas o saturadas pueden fallar. Divide las curvas en tramos más rectos. Contrasta los destellos y cruces estelares con las tomas.

El montaje ilustra recorridos acumulados. La selección es manual. Para identificar objetos, medir brillo, posición o tiempos, vuelve a las exposiciones originales. Una máscara de puentes vacía tampoco significa que todos los píxeles sean mediciones directas.

## Desarrollo

Desde la raíz, ejecuta `node --test tests/profiles.test.js` con Node.js 20 o posterior. Las pruebas usan señales sintéticas sin dependencias. La interfaz y la lectura de imágenes requieren PixInsight. Al informar de problemas incluye sistema, versión de PixInsight, dimensiones, modo y pasos. Quita rutas privadas y datos de ubicación de los registros.
