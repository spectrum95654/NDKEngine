# NDKEngine 0.5.0-dev1 — alcance, auditoría y pruebas

Base exacta: NDKEngine 0.4.0-dev1. Los 31 encabezados de modelos GDIEngine se conservan byte por byte. No se modifica GDIEngine. Esta entrega es experimental: **no es una APK validada ni una implementación completa de todos los 42 objetivos**.

## Inventario de los 42 puntos

`Base` = ya existía y se conserva; `Código` = implementación o adaptador incorporado, no validado en Android; `Parcial` = hay una base pero no cubre todos los requisitos del punto. Todos los puntos Android requieren prueba en dispositivo.

| Nº | Componente | Estado y alcance |
|---:|---|---|
| 1 | TextBox | Código: vista C++ y edición modal Android EditText con IME, modelo UTF-16, selección, validación y límite. No edición inline. |
| 2 | TextArea | Código: edición multilínea y preview C++ de las primeras líneas. |
| 3 | SearchBox | Código: icono, modo IME búsqueda; la app conecta la búsqueda y consume el resultado al confirmar. |
| 4 | PasswordBox | Código: máscara, mostrar/ocultar, FLAG_SECURE en diálogo, sin historial en modelo. No almacena credenciales automáticamente; no garantiza borrado de memoria. |
| 5 | NumericBox | Código: signo y decimal; filtro y validación final en diálogo; modelo admite estados intermedios. |
| 6 | ReadOnlyBox | Código: selección/copia en diálogo no editable. |
| 7 | DialogBox | Base C++ visual; puente `dialog` para información y confirmación nativas. Los estilos específicos de error/advertencia reutilizan el aviso C++. |
| 8 | File/FolderPicker | Código: SAF, URI persistente, selección/cancelación y creación de documento. |
| 9 | ExpandableList | Código: modelo de grupos/filas y demo de expansión; pintar listas grandes mediante VirtualList queda a cargo del host. |
| 10 | ChartView | Base líneas/barras; nuevo pintado de histórico con GDIHistory, reducción por columna y huecos. |
| 11 | Toast/Snackbar | Código: toast oficial, aviso C++ temporizado, sin polling permanente. Snackbar sin acción secundaria. |
| 12 | DataTable | Código: ordenación estable, selección múltiple, dibuja únicamente filas visibles. Datos en memoria; fuente externa y scroll de tabla no se integran aún en el demo. |
| 13 | LogView | Código: modelo acotado por bytes y líneas, búsqueda literal y preview virtualizado. Parcial: selección interactiva/copia de líneas, filtros/colores por nivel, navegación de resultados aún no expuestos como control completo. |
| 14 | StorageManager | Código: selección SAF, listar hijos, lectura/escritura base64 hasta 1 MiB y copia por streaming a caché privada hasta 512 MiB. No acceso indiscriminado a Download ni permisos MANAGE_EXTERNAL_STORAGE. |
| 15 | PermissionManager | Código: petición asíncrona, resultado concedido/denegado y manifiesto de notificaciones. Cada aplicación declara permisos necesarios. |
| 16 | ClipboardManager | Código: Android clipboard, texto en primer plano. |
| 17 | SettingsManager | Código: SharedPreferences privadas, guardado en worker; conserva studio.ini anterior. |
| 18 | NotificationManager | Código: canal y notificaciones oficiales, respeta permiso API 33+. |
| 19 | IntentManager | Código: abrir URL HTTP(S), abrir/compartir URI content, compartir texto. |
| 20 | LifecycleManager | Base de NativeActivity, modelo portable nuevo. Se mantiene guardado de Studio, limpieza y pausa; no restaura diálogo o tarea interrumpidos por muerte de proceso. |
| 21 | InsetsManager | Parcial: consulta insets por API 30+ y fallback, modelo work area; no edge-to-edge completo ni seguimiento continuo del IME en C++. El diálogo Android ajusta su área al teclado. |
| 22 | ThemeManager | Base temas; consulta tema Android y aplicación manual; diálogo respeta tema Studio. Sin seguimiento automático de cambios de tema fuera de consulta explícita. |
| 23 | AccessibilityBridge | Parcial: anuncio de accesibilidad y EditText/diálogos nativos accesibles; faltan nodos virtuales de controles dibujados en ANativeWindow y prueba TalkBack. |
| 24 | SecureStorage | Código: AES-GCM con clave Android Keystore, IV aleatorio del proveedor, AAD por nombre y ciphertext en preferencias privadas. Sin biometría ni garantía de hardware; probar recuperación/invalidación. |
| 25 | GestureManager | Base touch/drag/cancel; nuevo modelo tap/long press/drag. Multitáctil avanzado (pinch/rotate) pendiente. |
| 26 | ScrollView | Base scroll y scrollbar; modelo de inercia por tick explícito. Aún no conectado a todas las pantallas Studio. |
| 27 | LayoutManager | Código: filas y columnas, reutilizado en tabla. |
| 28 | ResponsiveLayout | Base AdaptiveLayout y DisplayMetrics; nuevo reparto de columnas. Validación en rotación/ventanas estrechas pendiente. |
| 29 | NavigationManager | Código: pila acotada, pestañas de Studio y navegación Atrás. |
| 30 | AnimationManager | Base loading por tiempo, nuevo modelo Animation. Sin temporizador continuo al estar inactivo. |
| 31 | HapticFeedback | Código: performHapticFeedback del sistema, respeta ajuste del usuario. |
| 32 | TaskManager | Código: worker perezoso, cola, cancelación cooperativa, entrega en hilo dueño, wake del looper. El destructor espera a las tareas; no se fuerza la interrupción de llamadas bloqueantes. |
| 33 | Daño selectivo | Código: DamageRegion y uso en cambios de editor + loading. El resto de cambios de layout/scroll/tema sigue con redraw completo; Android puede ampliar rectángulo. |
| 34 | Cachés | Base de iconos y máscaras de glifos acotadas; no se duplica. |
| 35 | NEON | Base ARM64 exclusiva sin cambios. Auditoría de rendimiento NEON real pendiente; las pruebas locales fueron escalares. |
| 36 | Modularidad | Código: opciones NDKE_BUILD_ADVANCED, NDKE_BUILD_APP_CONTROLS, NDKE_BUILD_ANDROID_PLATFORM además de Studio/device tests/benchmark. Granularidad por grupos, no cada control. |
| 37 | Fondo | Base: se liberan cachés en pausa/TERM_WINDOW/LOW_MEMORY. El worker termina trabajo en curso o espera; no servicio Android residente. |
| 38 | Fugas | Pruebas ASan/UBSan locales; faltan ciclos en ART/JNI/ANativeWindow reales. |
| 39 | Benchmark | Base benchmark fill/UI ARM64; contador local evento a ANativeWindow post (no latencia fotónica). No medición real en dispositivo. |
| 40 | CPU/RSS/PSS/energía | Base medición puntual de CPU durante espera y smaps_rollup; energía pendiente de Battery Historian/medición externa. |
| 41 | Enlace | Base static C++17, LTO, secciones y gc-sections; verificar resultado de compilación. |
| 42 | Tamaño | Código: reporte de bytes APK/.a en CI, alineación 16 KiB, verificación ELF y clases DEX; faltan tamaños reales del APK. |

## Diseño del puente Android

El renderer, los iconos, los modelos y la composición habitual siguen en C++. `PlatformActivity` (Java estándar sin dependencias externas) hereda de NativeActivity y se incluye desde `platform/android/java`. Es necesaria una clase DEX propia: **no quitar DEX**. El script histórico `strip_resource_dex.py` conserva su uso para APK antiguos con hasCode=false, pero no se ejecuta en la CI actual. Gradle usa hasCode=true. La comprobación de APK debe confirmar clase PlatformActivity y un solo ELF ARM64; el artefacto SDK incluye la fuente Java. El host Android requiere una única instancia activa del puente; las respuestas tienen ID único, se entregan al hilo nativo mediante cola acotada y ALooper_wake. No se debe modificar estado C++ en hilos Java.

```cpp
#include <ndkengine/android_platform.hpp>
#include <ndkengine/app_models.hpp>
// En android_main, en hilo nativo, después de tener app->looper:
ndke::AndroidPlatform platform(app->activity->vm, app->activity->clazz, app->looper);
ndke::TextEditModel text(ndke::EditKind::Text);
text.reset(u"NDKEngine");
auto id=platform.request("edit", "Repositorio", ndke::utf8(text.text()),
    int(text.kind()) | (int(text.limit())<<8)); // 0x40000000 = tema oscuro
// Tras cada wake, en hilo dueño:
for(auto& r:platform.drain())
    if(r.id==id && r.status==1) text.assign(ndke::utf16(r.value));
```

Estado de respuesta: `1` éxito, `0` cancelación o permiso denegado, `-1` error. `request` devuelve cero si el puente no está disponible o no admite la petición. Los servicios están expuestos como métodos de AndroidPlatform y operaciones genéricas. El archivo de importación devuelve una ruta **privada de caché**, no ruta pública; la app es responsable de borrarla tras usarla y limpiar caché huérfana. Las operaciones de escritura SAF son directas al documento elegido, no transaccionales; respaldar datos críticos previamente. La operación `children` devuelve JSON. Las claves SecureStorage no deben registrarse en logs ni pasarse a clipboard; el secreto sigue en memoria durante su uso.

Android moderno restringe la selección del directorio raíz Download mediante ACTION_OPEN_DOCUMENT_TREE: seleccionar un ZIP concreto con ACTION_OPEN_DOCUMENT, o una subcarpeta autorizada. No se promete acceso completo a Download por SAF. Para GitHubManagerNative se necesita diseñar su flujo de ZIP y Git aparte del motor.

## Pruebas realizadas

- 24 ejecutables de modelos originales + 4 ejecutables originales de renderer/graphics/display/advanced + 2 ejecutables nuevos `app_tests` y `app_controls_tests`: 30 ejecutables de pruebas pasados en Linux x86-64 con Clang ASan/UBSan. Para las pruebas gráficas se emplearon adaptaciones escalares temporales de renderer/coverage fuera del ZIP: no son pruebas NEON ni se cambiaron los archivos ARM64 de producción.
- Sintaxis de `studio.cpp` y `android_platform.cpp` comprobada con declaraciones Android simuladas y JNI OpenJDK (adaptando temporalmente la firma AttachCurrentThread de OpenJDK); no equivale a compilar o enlazar con NDK.
- Análisis sintáctico Java con JavacTask.parse, sin SDK Android (no verifica nombres/tipos de API ni ejecución).
- Sintaxis Python de herramientas de APK. No se ejecutó build.yml, audit.yml ni benchmark.yml en GitHub.
- No se generó APK ni se midieron RAM, CPU, latencia, batería o tamaño reales.

## Checklist para dispositivo

1. Ejecutar `Android ARM64 build`; verificar APK, JNI, DEX y firma antes de instalar. Si la clave Debug cambió no se puede actualizar la APK sin una firma compatible; no desinstalar sin guardar datos.
2. En Studio, pestañas **Texto** y **App**: probar teclado con tildes/emojis, teclado físico, selección y copiar/pegar, cancelación, campo de contraseña, campo numérico, multilinea, lectura; cambiar tema y rotar. Probar undo/redo de TextBox al confirmar. No se promete undo/redo por pulsación dentro del editor nativo; depende de Android/IME.
3. Probar archivos y carpetas SAF, cancelación, persistencia del permiso al reabrir, importación de ZIP a caché, lectura/escritura permitidas y errores. Probar API de notificaciones concedida y denegada, configuración y cifrado desde una aplicación de pruebas.
4. Probar tarea asíncrona y cerrar/reabrir Activity, cambiar pestañas, fondo, suspensión, reanudación, pérdida de superficie, Back. Comprobar que no hay redraw continuo. Probar log/tabla/histórico. Verificar TalkBack en campos nativos y anotar carencias de controles C++.
5. Ejecutar audit ARM64 y benchmark independiente; revisar ASan, tamaños, frames, PSS/RSS, CPU y latencia de evento a post. Medir batería aparte en dispositivo real. No equiparar la latencia de post con la de presentación física.
