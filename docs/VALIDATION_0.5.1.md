# NDKEngine 0.5.1-dev1 — retorno a APK sin DEX propio

Base: `NDKEngine_v0.5.0-dev1_source.zip`. Objetivo: retirar la clase Java propia y no distribuir ningún `.dex`. Se mantiene la API pública de Android, NDK, C++17, ARM64/NEON, los 31 modelos GDIEngine, el ID de aplicación y las bibliotecas estáticas. El código de renderizado no cambia. ART/framework Android siguen existiendo en el proceso.

## Empaquetado e integración

- `android.app.NativeActivity`, `android:hasCode="false"`; se elimina la inclusión Gradle del árbol Java y `platform/android/java/com/abelelias/ndkengine/PlatformActivity.java`.
- `build.yml`: tanto Release como Debug se procesan **antes** de firmar. `strip_resource_dex.py` solo admite eliminar clases `R`/`R$style` generadas y verifica manifiesto/payload. No elimina clases de aplicación inesperadas: falla. `verify_apk.py` rechaza cualquier entrada `.dex` y exige ELF AArch64 con alineación de segmentos de al menos 16 KiB, manifiesto nativo y paquete esperado cuando se proporciona build-tools. El APK crudo de Gradle puede incluir DEX de recursos; los artefactos finales deben carecer de él.
- No cambia la política de firma: Release sin firmar o con clave persistente propia, Debug firmado por CI. El cambio de `versionCode` es 5→6. No desinstales una versión con datos que quieras conservar si la firma es distinta.
- `src/android_entry.cpp` contiene un adaptador de entrada para `native_app_glue`: compilar **solo** `android_native_app_glue.c` con `ANativeActivity_onCreate=ndke_glue_onCreate`, enlazar el adaptador de entrada con `NDKEngineAndroid`. Para otra aplicación que gestione su propio ciclo de vida, invocar `attach_android_platform(activity)` en el hilo principal antes de iniciar el hilo propietario, y `hook_android_platform(activity)` después de instalar los callbacks originales. Crear `AndroidPlatform(activity, looper)` en el hilo de eventos. No sustituir después los callbacks envueltos. Un propietario por Activity. Las solicitudes se encolan, no esperan al hilo principal; las respuestas se drenan en el hilo propietario.

## Servicios portados

| Servicio | Implementación / alcance |
|---|---|
| 6 tipos de texto | `EditText`/`AlertDialog` del framework vía JNI directo, incluyendo teclado y selección nativos, Unicode y tipo numérico. Para guardar, marcar **Guardar cambios al cerrar** y pulsar **Cerrar**; sin marcar se descarta. El cierre se observa por recuperación de foco/reanudación de NativeActivity, sin polling en reposo. El campo Password usa el modo protegido de Android y FLAG_SECURE; no incluye botón mostrar contraseña. ReadOnly es seleccionable. No hay edición inline del campo C++ ni callback individual de botón. |
| Diálogo | Confirmación mediante casilla + cerrar, información mediante cerrar. |
| Portapapeles, haptics, toast, tema | JNI directo al sistema, en el hilo principal. |
| Preferencias | SharedPreferences; escritura con `apply()` (persistencia asíncrona, resultado indica aceptación de la llamada, no fsync). |
| Intents | Abrir HTTP(S), compartir texto y abrir Ajustes de la aplicación. |
| Notificaciones | API pública, canal y comprobación de permiso. Android 13+ necesita permiso concedido. |
| Permisos | Comprobación `checkSelfPermission`, `app_settings()` abre ajustes sin esperar resultado; repetir comprobación al volver. No se implementa diálogo dinámico con resultado. |
| Insets | Consulta bajo demanda, API 30+ con IME/barras/cutout, fallback de barras en API 26–29. |
| Keystore | JNI en trabajador bajo demanda, AES/GCM/NoPadding y alias/formato de v0.5.0 conservados; sin fallback a texto plano. Validar migración y funcionamiento en Android real antes de guardar credenciales reales. |
| Acceso a URI existentes | ContentResolver en trabajador bajo demanda: lectura/escritura hasta 1 MiB, importación privada hasta 512 MiB, listado limitado a 10 000 filas. El permiso debe existir previamente; no crea permisos ni permite acceso arbitrario al almacenamiento compartido. La escritura no es una transacción. El dueño elimina importaciones temporales después de usarlas. |
| FilePicker/FolderPicker/CreateFile | **No disponibles en esta variante**, NativeActivity no expone `onActivityResult` en la interfaz C del NDK. No usar APIs ocultas ni aparentar que se obtienen permisos SAF. |
| Accesibilidad | Los controles nativos del editor aprovechan accesibilidad del framework; anuncios con `announceForAccessibility`. El canvas personalizado no tiene árbol virtual TalkBack. |

`PlatformResult.status`: 1 éxito, 0 cancelado/denegado, -1 fallo, -2 no disponible. Las operaciones no implementadas devuelven -2. En Studio las opciones SAF se marcan N/D y muestran mensaje; siguen existiendo los modelos portátiles, renderizado, tareas y otros controles previos. No se afirma haber completado los 42 puntos.

## Concurrencia y limitaciones

Un `eventfd` registrado con `ALooper_addFd` en el hilo principal entrega solicitudes JNI sin subclases Java. El propietario recibe las respuestas por `ALooper_wake`. El trabajador de I/O/Keystore se crea bajo demanda, duerme en una condición sin polling, deja de aceptar trabajo al destruir la Activity y se une antes de retornar de la destrucción. Los proveedores remotos de contenido pueden bloquear operaciones JNI de I/O; la cancelación entre bloques no interrumpe una llamada de proveedor ya bloqueada. Falta medir esa situación y la latencia de destrucción. No hay un permiso amplio de almacenamiento ni se usan APIs privadas. Los datos sensibles no se escriben a logs.

## Validación de esta entrega

- Sintaxis de `android_platform.cpp`, `android_entry.cpp`, `studio.cpp` con Clang, JNI de OpenJDK y declaraciones de Android simuladas; no equivale a compilar o enlazar con NDK real.
- Validación local del manifiesto XML, workflows YAML, ausencia de fuentes Java en el ZIP completo y 9/9 pruebas de los scripts de APK sobre archivos sintéticos y herramientas simuladas (`python3 tests/test_apk_tools.py`). El SDK/NDK y un teléfono no están disponibles en el entorno de edición.
- Los modelos portátiles y los fuentes de renderizado/pruebas C++ anteriores se mantienen idénticos. Se volvieron a ejecutar 30/30 binarios de regresión host compilados para v0.5.0 con adaptadores escalares y sanitizadores; se comprobó igualdad byte por byte de los 84 archivos de entrada del núcleo/pruebas. No valida NEON real ni interacción Android.

Pruebas en dispositivo pendientes: arranque Debug y Release, comprobación de APK sin DEX, teclado/IME y selección (incluyendo Back, giro y suspensión), confirmación/cancelación, portapapeles y tema, permisos/notificaciones, Keystore y migración de datos, URI previamente autorizadas, latencia al destruir, memoria PSS/RSS, CPU y tamaño real. No se ha generado un APK en esta entrega.
