# AstroTrails para PixInsight

[English](README.md) · [Guía de uso (en inglés)](docs/guide.md) · [Compilación y distribución](docs/release.md) · [Cambios](CHANGELOG.md) · [Contribuir](CONTRIBUTING.md) · [Pruebas automáticas](https://github.com/Vasallo94/AstroTrails/actions/workflows/build.yml)

AstroTrails es un módulo de C++ que recupera las trazas de satélites y aviones que desaparecen al apilar. Las busca en tus tomas registradas y las incorpora a la foto procesada conservando su color y brillo relativo. Funciona sin conexión y crea imágenes nuevas sin modificar las originales.

## Instalación en PixInsight 1.9.6

**AstroTrails 0.9.0** es una versión preliminar firmada por Enrique Vasallo (`Vasallo94`), desarrollador certificado de PixInsight. PixInsight elige el paquete de tu sistema. No hace falta descargar un ZIP.

Abre **Resources → Updates → Manage Repositories → Add** y pega esta URL una sola vez.

```text
https://raw.githubusercontent.com/Vasallo94/AstroTrails/main/updates/
```

1. Pulsa **OK** en ambas ventanas. Abre **Resources → Updates → Check for Updates**.
2. Para instalar sólo AstroTrails, pulsa **Unselect All** y haz doble clic en **AstroTrails 0.9.0 (preview)**. Comprueba que queda marcado en verde y que la firma indica `Verified. Certified developer: Vasallo94`. Si no se verifica, detente y revisa la URL.
3. Pulsa **Apply** para descargar el paquete. Cuando termine, guarda tu trabajo y sal de PixInsight.
4. Al salir, deja marcado **Restart PixInsight** y pulsa **Yes**. Tras el reinicio, abre **Process → AstroTrails → AstroTrails**.

Las próximas versiones aparecerán en **Check for Updates**. Puedes comprobar la instalación en **Resources → Updates → View Installed Updates**.

**Compatibilidad.** Instalación desde el repositorio, reinicio y detección verificados en un Mac con Apple Silicon y PixInsight 1.9.6 build 1730. Se requiere macOS 14 o posterior. Windows y Linux requieren x64 con AVX2 y FMA. Ambas compilaciones superaron las pruebas automáticas y siguen pendientes de prueba en PixInsight. [Enviar un informe de prueba](https://github.com/Vasallo94/AstroTrails/issues/new?template=test_report.yml).

![Nebulosa de Orión cruzada por cientos de trazas recuperadas](docs/images/m42-trails.jpg)

La nebulosa de Orión con 412 trazas de varias noches.

![Cabeza de Caballo con varias familias de trazas diagonales](docs/images/ic434-trails.jpg)

La Cabeza de Caballo con 67 trazas.

![Pléyades con treinta trazas recuperadas](docs/images/m45-trails.jpg)

Las Pléyades con 30 trazas.

Un avión sobre las Pléyades. La línea continua es su luz roja. Los tramos blancos son sus destellos.

![Detalle de la traza de un avión con luz roja y destellos blancos](docs/images/m45-aircraft.jpg)

## Uso

1. En **Process → AstroTrails → AstroTrails**, elige una carpeta de tomas lineales registradas. Pulsa **Detectar trazas** y luego **Validar a resolución completa**.
2. Revisa las candidatas en verde o RGB y acepta las que quieras. Guarda una sesión para continuar después. El CSV exporta las mediciones y decisiones.
3. Elige la foto estirada y su integración lineal. Crea el montaje, la capa de trazas y una máscara editable en vistas nuevas. Guárdalos por separado.

![Panel de AstroTrails con la traza de un avión en revisión](docs/images/panel-es.jpg)

Cada montaje usa trazas de un solo objeto, filtro y tiempo de exposición. Para añadir otro tiempo, usa el primer montaje como foto procesada y repite con la integración correspondiente.

## Actualizaciones y desactivación

Para dejar de recibir actualizaciones, quita la URL en **Manage Repositories**. Para desactivar el módulo, desmárcalo en **Process → Modules → Manage Modules**, pulsa **Done** y reinicia PixInsight.

## Conviene saber

- El módulo de macOS lleva la firma de PixInsight y carece de firma Developer ID y notarización de Apple. Si el sistema bloquea la carga, mantén activadas las protecciones y [comunica el problema](https://github.com/Vasallo94/AstroTrails/issues/new?template=bug_report.yml).
- Las trazas deben ser rectas y medir al menos 300 px. Cada grupo necesita tres tomas o más.
- El color requiere tomas, integración y foto en RGB. Con cualquier entrada mono, la capa sale en gris.
- La foto procesada puede estar desplazada hasta 16 px por eje o girada 180°. Alinea antes cualquier otra versión.
- El brillo sigue una curva comprimida. La reconstrucción es ilustrativa y no sirve para fotometría ni astrometría.
- El módulo solo escribe las sesiones y los CSV que guardas, donde tú elijas. No se conecta a la red ni abre otros programas.

## Licencia

AstroTrails se publica con la [licencia MIT](LICENSE).

Este producto se basa en software del proyecto PixInsight, desarrollado por Pleiades Astrophoto y sus colaboradores (https://pixinsight.com/). AstroTrails es un proyecto independiente. Consulta los [avisos de terceros](THIRD_PARTY_NOTICES.txt).
