# NDKEngine v0.5.4 — primera fase de optimización gráfica

Base: 0.5.3-dev2. Se mantiene ARM64/NEON obligatorio, C++17, bibliotecas estáticas, renderizado por eventos, NativeActivity y ausencia de DEX propio. No se añaden servicios no gráficos ni dependencias.

## Cambios

- Círculos y arcos: clasificación radial conservadora del bloque de 4×4 submuestras. Píxeles exteriores se descartan; píxeles totalmente cubiertos de círculos y anillos completos se escriben directamente. Los bordes conservan el algoritmo original, incluyendo atan2 en sectores parciales. No cambia la interpolación RGBA existente.
- Sliders de la página UI: durante el arrastre, invalidación del panel correspondiente y, si cambia el valor principal, del progreso dependiente. Sin cambio de valor no se solicita otro dibujo. El inicio y final del gesto, cambios de foco, menús, notificaciones y cambios de superficie conservan el repintado completo cuando corresponde. El área devuelta por ANativeWindow_lock puede ser mayor a la solicitada.
- Diagnóstico: historial fijo de 120 cuadros correctamente entregados, tiempos de adquisición (incluye preparación mínima), dibujo CPU, entrega y área real del recorte; mínimo, máximo, media y P95 de la ventana. La media histórica original se conserva. No se mide presentación física ni latencia pantalla. Memoria privada = Private_Clean + Private_Dirty de smaps_rollup. Aciertos/fallos de las cachés de texto (por cadena, no por glifo) e iconos desde último vaciado. La lectura de memoria sigue siendo puntual. Se corrige el solapamiento del campo numérico con la etiqueta de latencia.
- Fallos lock/post: se descartan muestras fallidas y se invalida el tamaño previo para que el siguiente dibujo solicitado sea completo; no hay reintento activo continuo en reposo.
- Versión 0.5.4, versionCode 12, nombres de APK CI sin sufijo dev. Historial previo conservado.

## Auditoría de los 40 puntos

Estado referido al código, no a certificación en dispositivo. «Parcial» significa que existe base pero no se cumple todo el objetivo. Los nuevos controles y cambios arquitectónicos se difieren para no mezclar sus regresiones con esta fase.

| Nº | Punto | Estado y evidencia |
|---:|---|---|
| 1 | Daño selectivo | Ampliado: DamageRegion y arrastre de sliders de Studio. Falta resto de controles. |
| 2 | Clipping jerárquico | Parcial: Surface recortada en advanced.cpp y file_picker_view.cpp; no hay árbol de clips general. |
| 3 | Capas | Pendiente: superposición inmediata existente, no compositor general. |
| 4 | Transparencias NEON | Ya existe compose_coverage en coverage.cpp; radial optimizado en esta fase. No equivale a composición source-over general. |
| 5 | Caché geometría | Parcial: IconWorkspace conserva máscaras; no caché de caminos arbitrarios. |
| 6 | Búferes | Parcial: ANativeWindow y máscaras existentes; no pool nuevo. Medir antes de añadir. |
| 7 | Inercia | Pendiente: VirtualList y ScrollModel implementan desplazamiento, no fling general. |
| 8 | Agrupar eventos | Pendiente: Studio maneja movimientos individualmente; ahora evita invalidar valores repetidos de sliders. |
| 9 | VSync | Pendiente: carga animada usa espera de 34 ms; no AChoreographer. |
| 10 | Asignaciones | Parcial: primitivas sin asignación, cachés y texto sí asignan al fallar; no prometer cero global. |
| 11 | Recuperación superficie | Parcial: APP_CMD lifecycle y fallos de cuadro tratados; comprobar rotación/reanudación real. |
| 12 | Separar Studio | Parcial: UI/advanced/app_controls independientes; hit testing y ciclo de dibujo siguen en Studio. |
| 13 | Gradientes | Parcial: HSV específico en advanced.cpp; no API lineal/radial general. |
| 14 | Bézier/trazados | Pendiente: línea, arco, círculo y geometrías de iconos; falta API de paths. |
| 15 | Imágenes | Pendiente: no blit RGBA general. |
| 16 | Opacidad por capa | Pendiente: no compositor de capas; blend actual interpola canales. |
| 17 | TreeView | Pendiente: iconos de árbol y ExpandableList no constituyen árbol general. |
| 18 | SplitView | Pendiente. |
| 19 | Multilínea | Parcial: TextEditModel y editor JNI existentes, validar selección/IME. |
| 20 | Gráficas avanzadas | Parcial: UI::graph, paint_history y curvas; faltan escalas configurables, zoom y leyendas generales. |
| 21 | Memoria privada | Añadido diagnóstico puntual. |
| 22 | Dibujo | Añadido tiempo desde lock exitoso hasta post. |
| 23 | Adquisición | Añadido tiempo preparación/lock. |
| 24 | Entrega | Añadido tiempo de unlockAndPost; no presentación física. |
| 25 | Área redibujada | Añadido porcentaje de recorte efectivo. |
| 26 | Min/máx/P95 | Añadido FrameMetrics, ventana de 120. |
| 27 | Caché | Iconos existentes; texto añade contadores; ambos visibles en Info. |
| 28 | Escalar/NEON | Pendiente comparación equivalente en ARM64. Producción sigue exclusivamente NEON. |
| 29 | Memoria de recursos | Parcial: bytes de cachés, no desglose completo de buffers/JNI. |
| 30 | Asignaciones | Pendiente instrumentación por dibujo; no se añade allocator global. |
| 31 | Métricas | Parcial: Metrics/touch_metrics y GDILayout; algunos valores todavía locales. |
| 32 | Solapamiento | Corregido diagnóstico numérico; resto requiere pruebas a diversas densidades. |
| 33 | Contraste | Parcial: palette/check automático y temas; no auditoría global de contraste. |
| 34 | Estados | Parcial: ControlState existente, no todos los controles lo usan. |
| 35 | Tablet/paisaje | Parcial: AdaptiveLayout y ancho máximo 720 dp; validar en dispositivo. |
| 36 | Insets | Parcial: puente AndroidPlatform::insets; Studio no integra todos los casos. |
| 37 | Escalado de texto | Parcial: DisplayMetrics y AndroidText; validar recortes con fuentes grandes. |
| 38 | Teclado físico | Parcial: TAB, DPAD, Enter en Studio, verificar foco de todos los controles. |
| 39 | Multitáctil | Parcial: identifica puntero propietario, no reconocedor general de gestos. |
| 40 | Accesibilidad | Pendiente semántica de controles personalizados/TalkBack; no introducir DEX sin decisión. |

## Validación local

- Host x86_64: copia temporal con sustituciones escalares únicamente en renderer.cpp y coverage.cpp y retirada de -march=armv8-a en esa copia. 35/35 CTest Release. Los fuentes entregados no contienen esas sustituciones. Pruebas de 384 casos radiales comparados píxel a píxel con el algoritmo anterior, padding y dibujo parcial de sliders (ambos temas, región ampliada y exacta). Historial, wrap, P95 y porcentaje probados.
- Clang ASan/UBSan: 3/3 suites modificadas (graphics, radial, frame_metrics), en la misma variante host escalar.
- Empaquetado: 9/9 fixtures sintéticos de test_apk_tools.py. No se generó APK real.
- Studio: sintaxis C++17 verificada con declaraciones Android simuladas y encabezados JNI de host; no es una compilación NDK.
- Benchmark exploratorio en x86 escalar, mismo catálogo UI, medianas de tres ejecuciones alternadas (ms/op): botón 0.03579 → 0.04440; slider 0.01340 → 0.00566; anillo 3.08529 → 2.27258; carga 0.67399 → 0.45627. El botón no mejoró en esta muestra. Estos números no son predicción de rendimiento ARM64; validar variabilidad y regresiones con workflow benchmark.yml y dispositivo.
- Pendiente: compilación NDK, CI ARM64, actualización de APK y medición real de lock/dibujo/post, memoria, rotación, arrastre y animaciones. No se han añadido ni probado binarios Android.
