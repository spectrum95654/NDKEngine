# NDKEngine 0.5.7 — instrumentos gráficos

Base: ZIP completo 0.5.6. Sin eliminaciones ni cambios de ABI de los controles previos. Nueva unidad estática `instruments.cpp`; datos del llamador, coordenadas físicas, sin asignaciones internas ni temporizadores. Se mantiene el renderizador ARM64 NEON existente. Las nuevas rutinas son escalares, reutilizan Graphics y Renderer (rellenos NEON en ARM64).

## Auditoría de la ampliación aprobada

| Punto | Estado en 0.5.7 |
|---|---|
| 77 NavigationDrawer | Pendiente: reutilizar navegación existente, implementar vista lateral. |
| 78 BottomNavigation | Pendiente: hay pestañas y modelo de navegación; falta barra específica. |
| 79 Accordion | Parcial preexistente: ExpandableList y set_section_expanded; falta vista genérica. |
| 80 BottomSheet | Pendiente: PopupMenu y diálogo no equivalen a este control. |
| 81 Gauge | Implementado: escala de 270 grados, aguja, marcas y tema. |
| 82 RotarySlider | Implementado: mapeo táctil normalizado, zona central muerta, extremos en zona inferior, cancelación en Studio e invalidación de los diales. |
| 83 Heatmap | Implementado: matriz de intensidades, dos colores interpolados, separación y recorte de celdas. |
| 84 WaveformView | Implementado: envolvente mín/máx por columna, conserva picos, omite muestras no finitas. |
| 85 Rotación de imágenes | Parcial preexistente: Transform2D de puntos; remuestreo rotado pendiente. |
| 86 Superficies fuera de pantalla | Parcial preexistente: Surface acepta búfer del llamador; falta gestión reutilizable de superficies. |
| 87 Composición de capas | Parcial preexistente: draw_image y alpha_mask; falta composición general. |
| 88 Caché de controles | Pendiente: cachés de texto e iconos no equivalen a una caché de controles. |
| 89 Animaciones interpoladas | Pendiente: reutilizar modelos de carga y animación donde aplique. |
| 90 Transiciones | Pendiente. |
| 91 Hit-test no rectangular | Parcial: modelos de iconos/curvas y selector circular; falta abstracción genérica. |
| 92 Scroll bidireccional | Parcial: ScrollView existente; revisar soporte simultáneo en ambos ejes. |
| 93 Agrupación de dibujo | Pendiente: optimización general. |
| 94 Regiones independientes | Parcial: DamageRegion y recorte de superficie existentes; diales nuevos solicitan región localizada, Android puede ampliarla. |
| 95 NEON de nuevas primitivas | Pendiente de perfiles ARM64; no duplicar algoritmos sin medición. |
| 96 Benchmark individual | Parcial: se añaden 4 casos a benchmarks/ui.cpp; falta cubrir todo el catálogo. |

Los pendientes previos de 0.5.5–0.5.6 se mantienen. No se ha añadido lógica ajena al motor gráfico.

## Validación local

- CTest 37/37 (Release, copia temporal x86 con sustitución escalar de renderer.cpp y coverage.cpp y sin -march=armv8-a). No se distribuyen esas sustituciones.
- Nueva prueba: geometría y mapeo del dial, valores no finitos, matriz con partición no uniforme, igualdad de recorte parcial en Heatmap y WaveformView, conservación de picos y guardas de memoria.
- ASan/UBSan de nueva unidad: PASS en copia escalar.
- Sintaxis C++17 Studio: PASS con cabeceras Android simuladas y JNI de host; no prueba de ejecución ni de enlace Android.
- Empaquetado sintético: 9/9.
- Benchmark local escalar, media por operación (100): Gauge 4.328 ms; RotarySlider 3.815 ms (180x180 cada uno); Heatmap 8x8 0.005 ms (200x200); Waveform 2048 0.042 ms (700x100). No comparar directamente con dispositivo.
- Workflow benchmark exporta pruebas ARM64 de instrumentos y vectores. Deben ejecutarse en dispositivo; no se dispone de toolchain Android real en este entorno.

## Validación de dispositivo

Abrir Datos y desplazarse debajo de SplitView. Arrastrar RotarySlider, observar Gauge y porcentaje; cancelar toque, probar extremos y zona central. Verificar tema claro/oscuro, desplazamiento, Heatmap, WaveformView, rotación de pantalla y CPU en reposo. Confirmar el comportamiento del SplitView 0.5.6 antes de extender más el catálogo.
