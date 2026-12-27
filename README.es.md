# AstroTrails para PixInsight

[![Build](https://github.com/Vasallo94/AstroTrails/actions/workflows/build.yml/badge.svg)](https://github.com/Vasallo94/AstroTrails/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![PixInsight 1.9.6](https://img.shields.io/badge/PixInsight-1.9.6-informational)](https://pixinsight.com/)

[English](README.md) · [Guía de uso (en inglés)](docs/guide.md) · [Compilación y distribución](docs/release.md) · [Cambios](CHANGELOG.md) · [Contribuir](CONTRIBUTING.md)

El apilado borra los satélites y aviones que cruzaron tus tomas. AstroTrails los busca en las tomas registradas y los devuelve a tu foto terminada, con su color real y su brillo relativo.

![Pléyades con treinta trazas recuperadas](docs/images/m45-trails.jpg)

Un avión sobre las Pléyades. La línea continua es su luz roja. Los tramos blancos son sus destellos.

![Detalle de la traza de un avión con luz roja y destellos blancos](docs/images/m45-aircraft.jpg)

AstroTrails es un módulo C++ experimental para PixInsight 1.9.6. Funciona sin conexión y nunca modifica tus archivos ni las imágenes abiertas.

| Sistema | Estado |
| --- | --- |
| macOS 14 o posterior, Apple Silicon | Probado en PixInsight |
| Linux x64 | Pasa las pruebas automáticas. Sin probar aún en PixInsight |
| Windows x64 | Pasa las pruebas automáticas. Sin probar aún en PixInsight |

## Uso

1. En **Process → AstroTrails → AstroTrails**, elige una carpeta de tomas lineales registradas. Pulsa **Detectar trazas** y luego **Validar a resolución completa**.
2. Revisa las candidatas en verde o RGB y acepta las que quieras. Guarda una sesión para continuar después. El CSV exporta las mediciones y decisiones.
3. Elige la foto estirada y su integración lineal. Crea el montaje, la capa de trazas y una máscara editable en vistas nuevas. Guárdalos por separado.

![Panel de AstroTrails con la traza de un avión en revisión](docs/images/panel-es.jpg)

Cada montaje usa trazas de un solo objeto, filtro y tiempo de exposición. Para añadir otro tiempo, usa el primer montaje como foto procesada y repite con la integración correspondiente.

## Instalación

PixInsight solo carga módulos firmados por un desarrollador certificado o por el titular de la licencia de ese ordenador. La descarga firmada se publicará en [Releases](https://github.com/Vasallo94/AstroTrails/releases) cuando se complete la certificación. Hasta entonces puedes [compilar el módulo](docs/release.md) y firmarlo con tu identidad local.

Con un paquete firmado:

1. Descomprímelo en una carpeta permanente. Mantén juntos el módulo (`AstroTrails-pxm` terminado en `.dylib`, `.so` o `.dll`) y `AstroTrails-pxm.xsgn`.
2. En PixInsight abre **Process → Modules → Install Modules**, elige la carpeta, pulsa **Search** y después **Install**.
3. Reinicia PixInsight antes de hacer nada más. PixInsight 1.9.6 puede cerrarse de forma inesperada si se ejecuta un script entre la instalación y el reinicio.

Para actualizar, desactiva la versión anterior en **Process → Modules → Manage Modules**, reinicia PixInsight e instala la nueva. Guarda antes tu trabajo.

Para desinstalarlo, selecciona AstroTrails en **Process → Modules → Manage Modules** y borra después la carpeta.

## Conviene saber

- Las trazas deben ser rectas y medir al menos 300 px. Cada grupo necesita tres tomas o más.
- El color requiere tomas, integración y foto en RGB. Con cualquier entrada mono, la capa sale en gris.
- La foto procesada puede estar desplazada hasta 16 px por eje o girada 180°. Alinea antes cualquier otra versión.
- El brillo sigue una curva comprimida. La reconstrucción es ilustrativa y no sirve para fotometría ni astrometría.
- El módulo solo escribe las sesiones y los CSV que guardas, donde tú elijas. No se conecta a la red ni abre otros programas.

Probado con tres objetos y cámara en color de un solo observador. Se agradecen pruebas en Linux y Windows, con otras cámaras, datos mono y otras escalas en [Issues](https://github.com/Vasallo94/AstroTrails/issues/new/choose).

## Licencia

AstroTrails se publica con la [licencia MIT](LICENSE).

Este producto se basa en software del proyecto PixInsight, desarrollado por Pleiades Astrophoto y sus colaboradores (https://pixinsight.com/). AstroTrails es un proyecto independiente. Consulta los [avisos de terceros](THIRD_PARTY_NOTICES.txt).
