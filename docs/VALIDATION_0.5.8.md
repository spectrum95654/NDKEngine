# NDKEngine v0.5.8 — ampliación conjunta

Base: fuente completa 0.5.7. C++17, ARM64 NEON, enlace estático, sin nuevas dependencias, sin DEX propio ni servicios nuevos. La lógica específica de aplicaciones sigue fuera de la ampliación gráfica. Los ejemplos de Studio son demostraciones, no una aplicación final.

## Puntos 77–96

| Punto | Estado verificable |
|---|---|
| 77 NavigationDrawer | Vista lateral, scrim, cierre exterior/Back, navegación host. |
| 78 BottomNavigation | Barra reutilizable horizontal y selección; host decide anclaje inferior (muestra en Datos). |
| 79 Accordion | Geometría y pintura de cabeceras; contenido/expansión del llamador; reutiliza modelos existentes. |
| 80 BottomSheet | Panel inferior modal, scrim y cierre; arrastre para cierre aún pendiente. |
| 81–84 | Gauge, RotarySlider, Heatmap, WaveformView conservados de 0.5.7. |
| 85 | Transformación afín inversa de imágenes RGBA, rotación y filtros nearest/bilineal; no afecta a todos los controles existentes. |
| 86 | LayerBuffer reutilizable, presupuesto por capa, liberación explícita. |
| 87 | Composición ordenada de capas RGBA, opacidad y clip rectangular/redondeado. |
| 88 | Caché por clave de revisión; Studio reutiliza gradientes de Datos, libera al salir de la página, pausa, pérdida de ventana o memoria baja. |
| 89–90 | Interpolación lineal/smooth/ease-out y geometría de transición; API controlada por reloj del host. No hay transición automática ni scheduler VSync general. |
| 91 | Hit-test de rectángulo redondeado, elipse y polígono. |
| 92 | Scroll2D reutiliza dos ScrollView existentes; host controla gesto/inercia; Studio conserva scroll vertical general. |
| 93 | Lotes ordenados de rellenos recortados; no hay reordenamiento global automático. |
| 94 | DamageRegion conserva hasta ocho regiones y su unión; NativeWindow recibe unión y puede ampliarla. No hay composición por control universal. |
| 95 | Camino NEON explícito para copia/omisión de cuatro píxeles de capa opaca/transparente; gradientes opacos horizontales calculan una fila y copian, verticales usan Renderer NEON. Gradientes radiales y angulares, remuestreo y composición general siguen escalares. No se ha medido NEON real. |
| 96 | Benchmark ampliado a navegación, calendario, reloj, capas, imagen, toggle, check, radio, dropdown, range y tabs, además de casos previos. No cobertura exhaustiva por cada variante de cada control. |

## Pendientes anteriores y alcance

- TreeView: proyección de preorden con expansión y dibujo virtualizado de filas; host provee jerarquía. Studio demuestra expansión de raíz.
- CodeView: visor por filas numeradas, reutiliza servicio de texto; edición avanzada, resaltado sintáctico y tipografía monoespaciada específica aún no están implementados. El editor de texto existente permanece disponible.
- SearchBox: filtrado literal y sugerencias seleccionables; Studio utiliza el editor existente, actualiza al confirmar texto (no búsqueda viva por pulsación).
- DatePicker / TimePicker: calendario gregoriano, selección de días y dial de hora/minuto; demostraciones interactivas, cambio de mes y AM/PM.
- ImageView: escala, pan, zoom con dos punteros y botón, cancelación; imagen sintética RGBA de Studio, sin decodificador nuevo.
- ChartView: gráfica circular añadida; líneas/barras e histórico ya existentes. Leyendas, zoom de gráficas y áreas avanzadas pendientes.
- Clip redondeado aplicado a composición de capas; no clip arbitrario de todos los widgets. Los trazados multicomponente generales, drag-and-drop universal y accesibilidad completa quedan pendientes.
- No se cambia la estrategia de eventos del SplitView anterior. No se añade renderizado continuo en reposo. Falta comprobar respuesta en Android y medir PSS/CPU.
- No se promete que todos los 96 puntos estén cerrados: esta entrega incorpora APIs y demostraciones para el conjunto de familias, con las limitaciones descritas.

## Validación en este entorno

- 38 suites CTest en variante temporal x86 escalar (se sustituyeron renderer/coverage sólo en copia temporal y se omitió -march=armv8-a). Los archivos originales ARM64 se conservan en ZIP.
- Prueba nueva de catálogo/capas: geometría, calendario, hora, rotación nearest, presupuesto de caché, composición, búsqueda, captura y zoom, scroll, transición y regiones.
- ASan/UBSan del módulo nuevo en copia escalar: PASS.
- Benchmark UI ampliado ejecutado en x86; guardas de stride y memoria: PASS.
- Sintaxis C++17 Studio con JNI host y cabeceras Android simuladas: PASS (no equivale a compilar/enlazar APK).
- 9 pruebas sintéticas de empaquetado: PASS.
- Sin toolchain Android ARM64 disponible aquí; no hay APK ni pruebas reales de NEON/Android. Usar build.yml y benchmark.yml. Probar todas las muestras nuevas de Datos y verificar especialmente desplazamiento, SplitView, zoom, cambios de tema, Back y CPU en reposo.
