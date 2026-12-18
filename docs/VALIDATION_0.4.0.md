# NDKEngine 0.4.0-dev1 — extracción incremental de GDIEngine 0.8.45

Autor: Abel Elias Ledo Amachi. Base: NDKEngine-main (0.3.0-dev1) suministrado junto con GDIEngine-main (0.8.45). No se cambia GDIEngine. Los 31 encabezados portátiles originales se conservan; esta revisión añade adaptadores de pintura e interacción Android, no copia APIs Win32.

## Implementación

- `advanced.hpp` / `advanced.cpp`: lista virtual de altura fija con proveedor de textos bajo demanda, desplazamiento por píxel, hit-test y thumb mediante ScrollModel. Recorta a una sub-superficie sin asignar framebuffer. Studio genera 10 000 filas sin almacenar 10 000 cadenas. ListMetrics original sigue disponible para alturas variables.
- Selector HSV: espectro saturación/valor, barra de tono, muestra y texto HEX. API permite introducir RGB/HEX válido; Studio admite edición táctil, no entrada de texto HEX mediante IME. El espectro aún usa cálculo escalar de canales; no se presenta como optimización NEON.
- Editor de curva: reutiliza ThermalCurve/CurvePlot, añadir, arrastrar y eliminar nodos, respeta límites y monotonía. Una curva de demostración, sin control de hardware. El gesto cancelado restaura la curva/color anteriores.
- PopupMenu: usa popup_panel_bounds original; ajuste al área disponible, filas, índice visible, scroll, selección y estado deshabilitado de pintura. Studio utiliza el popup para las tres opciones existentes; el host decide la acción y debe respetar enabled. No hay submenús en cascada, multi-selección ni árbol de ventanas.
- Se mantienen motor ARM64, NEON de producción, NativeActivity, API de UI existente, workflows separados y modelos originales. No se añade dependencia externa ni DEX propio.

## Validación realizada en Linux x64

- 24 ejecutables de modelos portátiles originales: PASS.
- renderer (3000 casos), graphics y display: PASS con reemplazos escalares temporales de renderer/coverage, exclusivos del entorno de prueba; no se incluyen en ZIP y no prueban NEON real.
- advanced_tests: PASS con ASan/UBSan y los mismos reemplazos de prueba. Comprueba lista de 10 000 filas, scroll/índice, proveedor virtual, clipping y guardas, HSV/HEX, restricciones de curva y posicionamiento/scroll de popup.
- Se registra `advanced` en CTest y se añade binario de prueba para Android al workflow de benchmark. No se ha ejecutado CI ni compilado Studio con el NDK real en este entorno.

## Lo que aún falta respecto a GDIEngine

| Familia | Estado |
|---|---|
| 31 modelos portátiles | Conservados sin cambios |
| Lista avanzada | Altura fija virtualizada; faltan filas expandibles de altura variable, multiselección y cabeceras |
| Curvas | Una curva editable; faltan dos curvas simultáneas, marcadores y modo solo lectura |
| Selector color | HSV táctil, RGB/HEX por API; falta edición textual, paletas/diálogo completo |
| Popup | Menú plano y desplazable; faltan cascada, multi-dropdown y panel genérico |
| Grid | Pintura existente; faltan edición, cabeceras y desplazamiento multidireccional |
| Gráficas | Líneas y barras existentes; faltan modos históricos avanzados |
| OSD/avisos | Modelos e iconos existentes; faltan cola, expiración y presentación completa dentro de app |
| Texto | Rasterización JNI existente; faltan IME, composición, selección, portapapeles, accesibilidad |
| Render | NEON existente para relleno/composición; faltan mediciones y optimización HSV, daño generalizado |
| Modularidad | Biblioteca estática y GC de secciones existentes; falta selección explícita fina de módulos |
| Ventana/bandeja | Win32 no portable; Android lifecycle existente; falta validar insets, accesibilidad y notificaciones del sistema cuando correspondan |

No se pretende sustituir GDIEngine 1:1 ni declarar versión estable. Validar especialmente pantalla pequeña, desplazamiento, touch cancel, rotación, color y curva en dispositivo. No hay APK en esta entrega; GitHub Actions genera los artefactos.
