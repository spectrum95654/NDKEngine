# NDKEngine v0.5.5 — ampliación gráfica, fase 1

Base: 0.5.4. Se conserva C++17, ARM64 NEON obligatorio en producción, enlace estático, NativeActivity, sin DEX propio ni dependencias nuevas. No se modifica el renderer NEON ni se incorporan servicios no gráficos.

## API nueva

`ndkengine/vector_graphics.hpp`: gradientes lineal/radial/angular con hasta 256 paradas ordenadas; composición source-over de RGBA recto; interpolación de colores premultiplicados; imágenes RGBA en memoria (vecino más cercano o bilineal, sin decodificador); máscara alfa de 8 bits; subvista rectangular de superficie; transformación afín de puntos y rotación; aplanado adaptativo de Bézier cuadrática/cúbica con buffer del llamante; relleno par-impar de un polígono cerrado con antialiasing 4×4; segmentos discontinuos con extremos del stroke existente. No modifica la semántica de blend() anterior. Las nuevas rutinas son escalares; conservan el resto del motor NEON y no asignan memoria dinámica. No hay garantía de rendimiento para polígonos grandes, ni aceleración SIMD nueva. Las imágenes no pueden solaparse con el destino; los clips son relativos al padre y el llamante traduce coordenadas. El compositor usa RGBA recto, no premultiplicado de Android; para presentar superficies transparentes hay que respetar el formato del destino. El muestreo bilineal usa redondeo intermedio de 8 bits. Los trazados de múltiples subpaths, uniones y reglas de relleno adicionales quedan pendientes.

`ndkengine/containers.hpp`: FlowLayout sin asignaciones internas y con salida del llamante, alto de contenido (no limita al alto del viewport); SplitView horizontal/vertical, tamaños mínimos, proporción y arrastre. ScrollView con inercia ya existía en app_models.hpp; no se duplica. Studio: pestaña Datos ampliada con gradientes, ejemplo Bézier relleno y separador táctil arrastrable. Conserva navegación, controles y código previo; sin temporizadores nuevos. El resto de las nuevas primitivas queda probado por tests, no por una muestra visual de Studio.

## Auditoría de propuestas 41–76

Estados de código, no certificación en Android. Se aprovechan los modelos originales, sin duplicación.

| N.º | Punto | Estado |
|---:|---|---|
| 41 | Gradientes | Nuevo: lineal, radial, angular. |
| 42 | Bézier | Nuevo: aplanado adaptativo cuadrático y cúbico. |
| 43 | Trazados complejos | Parcial: polígono único antialias; sin subpaths ni stroker general. |
| 44 | Rotación | Nuevo: puntos; no rotación de bitmap/control completo. |
| 45 | Transformaciones | Parcial: transformación afín de puntos; no stack de transformaciones del renderer. |
| 46 | Escalado imágenes | Nuevo: nearest/bilinear RGBA. |
| 47 | Máscaras | Nuevo: alfa 8 bits source-over. |
| 48 | Línea discontinua | Nuevo: dash/gap mediante línea existente; el patrón punteado dedicado queda pendiente. |
| 49 | Composición RGBA | Nuevo: source-over y opacidad de imagen; sin compositor de capas general. |
| 50 | Clipping redondeado | Pendiente: subvista rectangular anidable añadida; no clip de forma. |
| 51 | StackLayout | Ya existe: GDILayout.hpp stack_layout. |
| 52 | GridLayout | Ya existe: GDILayout.hpp GridLayout. |
| 53 | FlowLayout | Nuevo: flow_layout. |
| 54 | ScrollView | Ya existe modelo con drag, fling y tick en app_models.hpp; integración general pendiente. |
| 55 | Expandibles | Parcial: ExpandableList de dos niveles existente. |
| 56 | Superpuestos | Parcial: PopupMenu y diálogos; no gestor de capas. |
| 57 | Navegación inferior | Pendiente control específico. |
| 58 | Panel lateral | Pendiente. |
| 59 | Doble pulsación | Pendiente generalización. |
| 60 | Pulsación prolongada | Revisar captura y temporización; pendiente generalización. |
| 61 | Arrastrar y soltar | Parcial: arrastre en controles, nuevo SplitView; no drag/drop general. |
| 62 | Pinch zoom | Pendiente. |
| 63 | Scroll ambos ejes | Modelo ScrollModel admite uso por eje; no contenedor completo de dos ejes. |
| 64 | Selección múltiple | DataTable dispone de selección múltiple; no general. |
| 65 | Captura por control | Parcial: Studio mantiene puntero propietario. |
| 66 | Cancelación/conflictos | Parcial: cancelación existente y restauración SplitView; sin árbitro general. |
| 67 | Virtualización | VirtualList existente; tabla/árbol pendientes de API general. |
| 68 | Cachés acotadas | Existen cachés de texto/iconos; no se cambia su política en esta fase. |
| 69 | Superficies temporales | Pendiente pool; nueva subvista sin copiar memoria. |
| 70 | Controles visibles | Parcial: clipping y VirtualList; no árbol general de visibilidad. |
| 71 | Invalidación individual | Parcial desde 0.5.4; no se generaliza en esta fase. |
| 72 | Texto estático | Caché existente; pendiente medir y optimizar. |
| 73 | Enlace selectivo | Bibliotecas estáticas y opciones CMake existentes; nuevas primitivas en unidad independiente. |
| 74 | Animaciones opcionales | Ya existe animación de carga por eventos/espera; VSync pendiente. |
| 75 | Equivalencia NEON/escalar | Pendiente prueba directa ARM64. |
| 76 | Benchmark individual | Catálogo parcial existente; faltan las nuevas primitivas y resto de controles. |

Controles aprobados que no se completan en esta entrega: TreeView general, CodeView, SearchBox con sugerencias (ya existe edición Search), DatePicker, TimePicker, ImageView interactivo (se proporciona vista RGBA y blit, no zoom interactivo), ChartView general (gráficas existentes). SplitView dispone de modelo y demostración táctil. No se afirma que las 36 propuestas estén terminadas.

## Validación local

- 36/36 CTest Release en x86_64, con renderer.cpp y coverage.cpp escalares de la copia temporal anterior y sin -march en esa copia. Fuentes de producción sin sustituciones. Nueva suite vector_graphics: alfa, paradas, clipping y padding, escalado, máscaras, Bézier, rotación, polígonos, líneas discontinuas, FlowLayout y SplitView.
- Nueva suite vector_graphics: ASan + UBSan sin errores en la variante local escalar.
- 9/9 pruebas sintéticas de empaquetado APK.
- Studio: sintaxis C++17 con cabeceras Android simuladas; detectó una colisión inicial de ScrollView, resuelta conservando el original. No es compilación NDK real.
- No se ha ejecutado CI ARM64, creado APK ni medido tiempos en Android. Pendiente validar rendimiento de gradientes/polígonos y arrastre real. Se recomienda validar esta fase antes de introducir más controles. 
