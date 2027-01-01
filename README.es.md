# AstroTrails para PixInsight

[English](README.md) · [Guía de uso (en inglés)](docs/guide.md) · [Compilación y distribución](docs/release.md) · [Cambios](CHANGELOG.md) · [Contribuir](CONTRIBUTING.md) · [Pruebas automáticas](https://github.com/Vasallo94/AstroTrails/actions/workflows/build.yml)

AstroTrails es un módulo de C++ que recupera las trazas de satélites y aviones que desaparecen al apilar. Las busca en tus tomas registradas y las incorpora a la foto procesada conservando su color y brillo relativo. Funciona sin conexión y crea imágenes nuevas sin modificar las originales.

## Instalación

En PixInsight 1.9.6, abre **Resources → Updates → Manage Repositories → Add** y pega esta dirección una sola vez.

```text
https://raw.githubusercontent.com/Vasallo94/AstroTrails/main/updates/
```

Guarda los cambios y ejecuta **Resources → Updates → Check for Updates**. Selecciona **AstroTrails**, comprueba la firma de `Vasallo94`, pulsa **Apply** y sigue las indicaciones para reiniciar PixInsight. Abre **Process → AstroTrails → AstroTrails**. Las siguientes versiones llegarán por el mismo canal.

Si lo instalaste a mano, desactiva primero la copia manual en **Process → Modules → Manage Modules** y reinicia PixInsight. Si aparece un aviso de firma, detén la instalación y comprueba la dirección y las actualizaciones de PixInsight.

## Descarga manual

[**AstroTrails 0.9.0**](https://github.com/Vasallo94/AstroTrails/releases/tag/v0.9.0) es una versión preliminar para PixInsight 1.9.6. **Enrique Vasallo** (`Vasallo94`), desarrollador certificado de PixInsight, ha firmado los tres módulos.

| Sistema | Descarga | Pruebas |
| --- | --- | --- |
| Windows x64 | [ZIP](https://github.com/Vasallo94/AstroTrails/releases/download/v0.9.0/AstroTrails-0.9.0-windows-x64-candidate.zip) · [SHA-256](https://github.com/Vasallo94/AstroTrails/releases/download/v0.9.0/AstroTrails-0.9.0-windows-x64-candidate.zip.sha256) | Pruebas automáticas superadas. Pendiente de probar en PixInsight. |
| Linux x64 | [ZIP](https://github.com/Vasallo94/AstroTrails/releases/download/v0.9.0/AstroTrails-0.9.0-linux-x64-candidate.zip) · [SHA-256](https://github.com/Vasallo94/AstroTrails/releases/download/v0.9.0/AstroTrails-0.9.0-linux-x64-candidate.zip.sha256) | Pruebas automáticas superadas. Pendiente de probar en PixInsight. |
| macOS 14 o posterior, Apple Silicon | [ZIP](https://github.com/Vasallo94/AstroTrails/releases/download/v0.9.0/AstroTrails-0.9.0-macOS-arm64-candidate.zip) · [SHA-256](https://github.com/Vasallo94/AstroTrails/releases/download/v0.9.0/AstroTrails-0.9.0-macOS-arm64-candidate.zip.sha256) | Instalación y carga verificadas en PixInsight 1.9.6, build 1730. |

[Instalación manual](#instalación-manual) · [Enviar un informe de prueba](https://github.com/Vasallo94/AstroTrails/issues/new?template=test_report.yml)

![Pléyades con treinta trazas recuperadas](docs/images/m45-trails.jpg)

Un avión sobre las Pléyades. La línea continua es su luz roja. Los tramos blancos son sus destellos.

![Detalle de la traza de un avión con luz roja y destellos blancos](docs/images/m45-aircraft.jpg)

## Uso

1. En **Process → AstroTrails → AstroTrails**, elige una carpeta de tomas lineales registradas. Pulsa **Detectar trazas** y luego **Validar a resolución completa**.
2. Revisa las candidatas en verde o RGB y acepta las que quieras. Guarda una sesión para continuar después. El CSV exporta las mediciones y decisiones.
3. Elige la foto estirada y su integración lineal. Crea el montaje, la capa de trazas y una máscara editable en vistas nuevas. Guárdalos por separado.

![Panel de AstroTrails con la traza de un avión en revisión](docs/images/panel-es.jpg)

Cada montaje usa trazas de un solo objeto, filtro y tiempo de exposición. Para añadir otro tiempo, usa el primer montaje como foto procesada y repite con la integración correspondiente.

## Instalación manual

1. Guarda tu trabajo. Si ya tienes AstroTrails, desactívalo en **Process → Modules → Manage Modules** y reinicia PixInsight.
2. Descarga el ZIP de tu sistema y descomprímelo en una carpeta permanente. Conserva el módulo (`.dll`, `.so` o `.dylib`) junto a su archivo `AstroTrails-pxm.xsgn`. Usa una carpeta distinta para cada sistema.
3. En **Process → Modules → Install Modules**, elige la carpeta y pulsa **Search**. Comprueba que PixInsight reconoce la firma de `Vasallo94`. Si la identidad es desconocida, ejecuta **Resources → Updates → Check for Updates**, reinicia y repite la búsqueda.
4. Si la firma es válida, pulsa **Install** y **reinicia PixInsight de inmediato**, antes de ejecutar scripts. Abre **Process → AstroTrails → AstroTrails**.

Windows y Linux requieren un procesador x64 con AVX2 y FMA. El módulo de macOS lleva la firma de PixInsight y carece de firma Developer ID y notarización de Apple. Si el sistema bloquea la carga, mantén activadas las protecciones y [comunica el problema](https://github.com/Vasallo94/AstroTrails/issues/new?template=bug_report.yml).

Para dejar de recibir actualizaciones, retira la URL en **Manage Repositories**. Para desactivar el módulo, usa **Process → Modules → Manage Modules**. Si lo instalaste a mano, solo debes borrar la carpeta que creaste para esa copia.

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
