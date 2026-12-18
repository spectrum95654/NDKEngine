# NDKEngine v0.6.0
**Abel Elias Ledo Amachi** — motor gráfico nativo experimental para Android. Las secciones iniciales conservan la descripción histórica del prototipo v0.1.0. Para el estado actual, ver [migración sin DEX](docs/VALIDATION_0.5.1.md) y [auditoría histórica de los 42 puntos](docs/VALIDATION_0.5.0.md).

## Objetivo
Motor 2D C++17, ARM64, enlace estático modular, sin WebView, frameworks de UI, servicios, permisos de red ni root. El núcleo se enlaza en la biblioteca compartida de la aplicación, como requiere NativeActivity. Desde v0.5.1 el acceso a IME y servicios usa JNI directo a clases públicas del framework, sin código Java propio ni DEX en el APK final. Usa el framebuffer de ANativeWindow (no el framebuffer físico ni acceso privilegiado).

## Qué contiene
- `NDKEngine`: biblioteca estática con superficies RGBA8888, clipping, stride, relleno de rectángulos y bordes redondeados, fuente bitmap ASCII de diagnóstico y backends escalar/NEON.
- `NDKEngineStudio`: NativeActivity, renderizado por eventos, botones táctiles, slider, tema claro/oscuro y selector de backend. No requiere ninguna app externa.
- `tests`: controles de límites, guardas, stride, color, fuente y paridad aleatoria.
- `benchmarks`: relleno 1080×2400, medición local de CPU; el backend escalar puede ser autovectorizado por el compilador, no se interpreta como CPU sin SIMD.
- `tools/verify_apk.py`: comprobación de contenido ARM64, ELF, y alineación de segmentos 16 KiB. No sustituye a una prueba funcional.
- tres workflows independientes.

## Compilar desde GitHub (sin Android Studio)
1. Crear repositorio vacío **NDKEngine** en GitHub (privado si deseas). Extraer este ZIP y subir **el contenido** de la carpeta NDKEngine a la raíz, incluida la carpeta oculta .github.
2. En Actions, seleccionar **Android ARM64 build**, ejecutar Run workflow si no arrancó automáticamente al subir el código.
3. En la ejecución completada, abrir Artifacts y descargar **NDKEngineStudio-arm64-debug**. Extraer su APK e instalarlo en Android. El sistema puede pedir permiso de instalación para el navegador/gestor de archivos utilizado.
4. **NDKEngineStudio-arm64-release** contiene APK Release *sin firmar*, biblioteca estática y encabezados. Para instalar la Release se requiere firmarla con una clave persistente propia. Las claves Debug de diferentes runners pueden cambiar; Android no permitirá actualizar sobre una firma distinta. Desinstalar elimina los datos de la versión anterior: no hacerlo si hay datos importantes.
5. **Renderer audit** se ejecuta bajo demanda o con etiquetas v*. **Fill benchmark** se ejecuta bajo demanda sin bloquear la compilación del APK.

No se necesita un secreto ni cuenta de desarrollador Play para probar la variante Debug. No se publica automáticamente una Release de GitHub ni se genera una clave de producción.

## Herramientas fijadas
- JDK 17, Gradle 8.9, Android Gradle Plugin 8.7.3, SDK compile 35, NDK r28c (28.2.13676358), CMake 3.22.1.
- minSdk 26, targetSdk 34 provisional para pruebas por instalación directa sin edge-to-edge obligatorio. No es una entrega Play Store. Migrar target/insets antes de publicación.
- Solo arm64-v8a; nada de x86/ARM32.
- Gradle es herramienta de empaquetado, no dependencia en tiempo de ejecución.
- No se incluye Gradle Wrapper binario; setup-gradle instala Gradle en GitHub Actions. Para compilación manual se necesita la misma versión ya instalada.

## Pruebas manuales
Linux con CMake:
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DNDKE_BUILD_STUDIO=OFF
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```
Alternativa sin CMake:
```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude src/renderer.cpp tests/renderer_tests.cpp -o ndke_tests
./ndke_tests
```
Para probar el benchmark ARM64 y la paridad NEON, descargar el artefacto de Fill benchmark. En un ordenador con ADB y depuración USB habilitada:
```sh
adb push ndke_benchmark /data/local/tmp/ndke_benchmark
adb push ndke_device_tests /data/local/tmp/ndke_device_tests
adb shell chmod 700 /data/local/tmp/ndke_benchmark /data/local/tmp/ndke_device_tests
adb shell /data/local/tmp/ndke_device_tests
adb shell /data/local/tmp/ndke_benchmark
adb shell dumpsys meminfo com.abelelias.ndkengine.studio
adb logcat -s NDKEngine
```
Para verificar reposo, observar que no aumenta el contador de frames en logcat sin interacción. Probar fondo/primer plano, rotación, slider y tema; registrar problemas y versión de Android.

## Estado real
Validado localmente el núcleo C++ sobre Linux x86_64 usando GCC 14, no el APK. No hay Android SDK/NDK ni CMake/Gradle en el entorno actual. No se ha ejecutado GitHub Actions en un repositorio remoto. Pendiente comprobar compilación Android, APK, instalación, NEON real, consumo, diseño y ciclo de vida en dispositivo. No se afirma una cifra de RAM/CPU móvil. Aún no se compara Canvas/GPU.
 
La fuente bitmap es deliberadamente mínima, no adecuada para una aplicación final; falta motor de texto Unicode, IME, accesibilidad, persistencia, insets, controles completos y antialiasing. El backend v0.1 redibuja toda la superficie cuando hay un cambio (no un bucle de FPS), sin optimización de regiones sucias por ahora. Las primitivas reemplazan píxeles; no implementan mezcla alfa.
 
No se modificó GDIEngine ni GitHubManagerNative.

## NDKEngine 0.2.0-dev1 — migración GDIEngine

La capa de gráficos, iconos y controles se amplía con los modelos portátiles de GDIEngine v0.8.45. Ver [inventario de módulos, alcance y validación](docs/MIGRATION_GDIENGINE_0.8.45.md). Las secciones anteriores describen la base v0.1.0; la fuente diagnóstica, la firma Debug efímera y el empaquetado nativo siguen vigentes. El catálogo Android nuevo requiere validación en dispositivo.

## 0.3.0-dev1 — consolidación experimental

Nueva capa de métricas, distribución adaptable sin zoom global, texto Unicode suavizado mediante el adaptador estático opcional `NDKEngineAndroid` (JNI hacia el rasterizador público de Android, sin DEX propio), controles táctiles revisados, diagnóstico y firma opcional. Ver [estado real y pruebas pendientes](docs/VALIDATION_0.3.0.md). La versión todavía requiere validación NDK/ARM64 y de dispositivo antes de considerarse estable.

## 0.4.0-dev1 — controles avanzados

Selector HSV/RGB/HEX (API), editor táctil de curva, lista virtual con scroll continuo y menú emergente anclado. Reutiliza modelos originales sin modificaciones. Ver [auditoría y pendientes](docs/VALIDATION_0.4.0.md).

## 0.5.0-dev1 — base de aplicaciones (histórico)

- Campos C++ TextBox, TextArea, SearchBox, PasswordBox, NumericBox y ReadOnlyBox con modelo compartido UTF-16 y edición modal mediante controles oficiales Android. No son campos inline C++ editables todavía.
- Puente Java/JNI para IME, SAF, portapapeles, permisos, preferencias, notificaciones, intents, tema, insets, haptics, anuncios accesibles y Android Keystore. APK con DEX propio obligatorio, sin Compose/Flutter/WebView.
- Nuevos modelos y pintura para aplicación, tabla, histórico, log, layout, navegación, gestos, inercia, tareas y daño selectivo. Studio incorpora Texto y App.
- El alcance, usos del puente y limitaciones están en [VALIDATION_0.5.0.md](docs/VALIDATION_0.5.0.md). La compilación SDK/NDK y validación móvil son pendientes.

Opciones CMake: `NDKE_BUILD_ADVANCED`, `NDKE_BUILD_APP_CONTROLS` y `NDKE_BUILD_ANDROID_PLATFORM` (ON por defecto); Studio necesita los tres módulos. Para apps sin Studio, desactivar `NDKE_BUILD_STUDIO`; desactivar el adaptador de servicios Android si la app solo usa rasterización de texto.

## 0.5.1-dev1 — APK sin DEX propio

`NativeActivity` con `hasCode=false`, servicios JNI directos y verificación estricta de DEX en Release/Debug antes y después de firmar. El editor nativo conserva IME y selección, con casilla para confirmar al cerrar. SAF de nueva selección y resultados de permisos dinámicos no disponibles; consultar [VALIDATION_0.5.1.md](docs/VALIDATION_0.5.1.md) para integración y límites. El renderizador, los modelos y los tres workflows independientes se conservan.

## 0.5.1-dev2 — corrección JNI NDK r28

Se corrige `AttachCurrentThread` en `src/android_platform.cpp` usando la interfaz C++ de Android (`JNIEnv**`). Sin cambios en el manifiesto, renderizador o política sin DEX. Compilación Android real pendiente.

## 0.5.2-dev1 — edición en campo y exploración local

Los seis campos usan un `EditText` del framework, alojado en un `PopupWindow` no modal del tamaño de la casilla (sin diálogo de edición, sin casilla de confirmación). La ventana separada es necesaria porque NativeActivity entrega su superficie al renderizador C++. El valor se valida al terminar. La app consulta geometría/cierre cada 150 ms exclusivamente durante la sesión de edición, sin polling en reposo. En API 30+ intenta detectar la ocultación del IME para terminar la edición. Los ajustes de geometría y el teclado deben validarse físicamente.

Studio incluye un explorador de rutas locales C++ (`file_picker.hpp`) que reutiliza `VirtualList` y `TaskManager`. Se inicia en el almacenamiento compartido autorizado; permite navegar, filtrar por extensión, ordenar por nombre/fecha/tamaño, crear carpetas y seleccionar archivos/carpetas. Recuerda la última ubicación en almacenamiento privado. En Android 11+ requiere activar manualmente el permiso de todos los archivos; no es SAF. El permiso se declara solamente en el manifiesto de Studio, no es obligatorio para aplicaciones consumidoras. En Android 8–10 se solicita el permiso de almacenamiento clásico; volver a pulsar el selector comprueba de nuevo el permiso. Ver [validación](docs/VALIDATION_0.5.2.md).

## 0.5.2-dev2 — hotfix de compilación

Compatibilidad con los iteradores de `std::filesystem::path` de libc++ (Android NDK r28): referencia constante para los componentes de ruta en `FilePicker::checked`. Sin cambios funcionales, de permisos ni de política sin DEX.

## 0.5.4 — optimización gráfica y diagnóstico

Clasificación radial conservadora para círculos/anillos, daño selectivo durante arrastre de sliders, historial fijo de tiempos por etapa y memoria privada en Info. Sin cambios de tecnología ni servicios nuevos. Véase [auditoría de 40 puntos y validación](docs/VALIDATION_0.5.4.md).

## 0.5.3-dev1 — explorador renovado
Vista reutilizable `file_picker_view.hpp`, iconos vectoriales por tipo, acciones compactas, búsqueda por nombre, accesos rápidos y archivos ocultos. El host conserva permisos, tareas y confirmación de selección.

## 0.5.3-dev2 — navegación Atrás
El gesto o botón Atrás utiliza la ruta de compatibilidad de NativeActivity: cierra el editor o menú, cancela una lectura en curso, sube de carpeta o cierra el selector en la raíz. No se implementa la animación predictiva moderna ni se añaden DEX. Validar en Android real.

## 0.5.5 — primitivas vectoriales y contenedores

API `ndkengine/vector_graphics.hpp` y `ndkengine/containers.hpp`: gradientes, composición RGBA source-over, máscaras, imágenes en memoria, Bézier, polígonos, transformaciones de puntos, recorte rectangular anidado, FlowLayout y SplitView. Se conserva el ScrollView con inercia existente. Consulta [alcance y validación](docs/VALIDATION_0.5.5.md).

## 0.5.6 — fluidez de SplitView y polígonos

Arrastre con captura del punto inicial, invalidación localizada y rasterizado por intersecciones de scanline. Véase [validación](docs/VALIDATION_0.5.6.md).

## 0.5.7 — instrumentos gráficos

`ndkengine/instruments.hpp`: Gauge, RotarySlider (escala normalizada), Heatmap y WaveformView (envolvente min/máx). Modelos y datos del llamador, sin asignaciones internas. Studio: sección Instrumentos gráficos en Datos. El selector circular invalida solo el área de los dos diales y su valor. Véase [validación](docs/VALIDATION_0.5.7.md).


## 0.5.8 — catálogo gráfico y composición

- `catalog_controls.hpp`: navegación horizontal/vertical, geometría de Drawer/BottomSheet, Accordion, TreeView virtualizado, visor de código por filas, sugerencias de búsqueda, calendario y reloj, ImageView y gráfica circular. El llamador conserva modelos, datos, selección y acciones.
- `layers.hpp`: superficies reutilizables con presupuesto explícito, composición de capas RGBA, transformación afín, recorte redondeado antialias, hit-test geométrico y lotes de rellenos ordenados. El contenido de caché se invalida mediante clave de revisión del llamador. La copia de capas opacas tiene un camino NEON ARM64.
- `interaction.hpp`: captura táctil de dos punteros, zoom, doble toque, desplazamiento en dos ejes, interpolación y transición de paneles bajo reloj del llamador. No se añade ningún temporizador o hilo residente.
- Studio: nuevos ejemplos bajo Datos, caché acotada de gradientes, pan/zoom de la muestra RGBA, búsqueda editable mediante el puente de texto existente. El ZIP completo sustituye a 0.5.7; el diferencial no elimina archivos.
- Consultar `docs/VALIDATION_0.5.8.md` para los límites y la validación pendiente en Android.

## 0.5.9 — controles técnicos
API `ndkengine/technical.hpp`: texto por segmentos, chips, pasos, historial, selector numérico, estrellas, cinco gráficas técnicas, diagramas, reglas y modelos de edición. Muestras estáticas en Datos. Consultar `docs/VALIDATION_0.5.9.md` para alcance y pendientes.

## 0.6.0 — avance de cierre
Interacción táctil de cinco muestras técnicas, solicitud de cuadro bajo demanda con AChoreographer y composición NEON sobre destino opaco. Ver `docs/VALIDATION_0.6.0.md` para límites y validación.
