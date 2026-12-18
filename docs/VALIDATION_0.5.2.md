# NDKEngine 0.5.2-dev1 — puntos 43–57

| Punto | Implementación | Validación |
|---|---|---|
| 43–44 | EditText de sistema en PopupWindow sin título ni dim; no AlertDialog ni checkbox para edición. | Sintaxis; alineación real pendiente. |
| 45–46 | Foco nativo, IME, selección y cierre al ocultarse IME (API 30+ si reportado) o cerrar ventana; scroll ajustado con área visible. | Sintaxis; prueba de dispositivo pendiente. |
| 47–48 | FilePicker C++ común, interfaz Studio, selección local de archivo o carpeta. | Pruebas del modelo; Android pendiente. |
| 49 | Android 11+: MANAGE_EXTERNAL_STORAGE y autorización explícita en Ajustes. Android 8–10: permisos clásicos. | Sintaxis; conceder/denegar en dispositivo pendiente. |
| 50–53 | Navegación, filtro por extensión, ordenación por nombre/fecha/tamaño y creación de carpeta. | Pruebas ASan/UBSan del modelo. |
| 54 | VirtualList existente y scrollbar; escaneo en TaskManager existente. | Sintaxis; interacción pendiente. |
| 55 | Última carpeta en archivo privado de Studio, validada al restaurar. | Modelo probado; persistencia Android pendiente. |
| 56 | Errores visibles, selección validada, rechazo de enlaces y Android/data y Android/obb; límite 50 000 entradas. | Pruebas del modelo. |
| 57 | Pestañas Texto/App de Studio actualizadas. | Instalación y prueba real pendientes. |

## Integración

`AndroidPlatform::edit_inline` devuelve un id de sesión. `update_editor` recibe el rectángulo en píxeles del framebuffer, actualiza la ventana y responde con el límite visible inferior; `close_editor` finaliza y entrega el texto por el id original. Las llamadas al framework se ejecutan en el hilo principal. Studio consulta cada 150 ms mientras edita (se detiene al cerrar o pausar), no utiliza un temporizador permanente. La edición del texto ocurre en EditText; el modelo C++ recibe el resultado al cerrar, no cada pulsación. El campo activo puede verse ligeramente distinto al dibujado por C++, y la ventana de edición puede consumir el primer toque fuera del campo. En Android 26–29 el cierre se realiza al perder la ventana de edición o mediante Atrás; no se garantiza detección de ocultación del IME. La composición de teclado, ajuste de posición y cierre deben probarse en dispositivos y orientaciones reales.

`AndroidPlatform::storage_access(true)` devuelve la raíz compartida autorizada o abre ajustes/solicita permiso; el usuario debe volver a seleccionar Archivo/Carpeta tras regresar. `FilePicker` es un modelo reutilizable de rutas locales, la interfaz concreta se encuentra en Studio. Los selectores SAF existentes siguen devolviendo no disponible; no se elude el aislamiento de otras apps. Los resultados de selección son rutas locales, no URI SAF. La comprobación de rutas protege la navegación normal, no garantiza aislamiento frente a modificaciones concurrentes maliciosas de la misma carpeta. Para publicar en Google Play hay restricciones especiales del permiso de todos los archivos. Solo Studio lo declara por ahora.

## Prueba manual pendiente

1. Instalar actualización firmada con la misma clave; verificar APK sin DEX con CI.
2. Abrir Texto: escribir dentro de TextBox y TextArea; tildes, emoji, selección, pegar, ocultar teclado, deshacer; comprobar campos inferiores, rotación y volver desde segundo plano. Probar NumericBox y PasswordBox sin registrar su contenido, ReadOnlyBox sin edición.
3. App > Archivo: denegar acceso y comprobar aviso; autorizar en Ajustes > volver > Archivo. Navegar a Download, filtrar .zip, ordenar, seleccionar. App > Carpeta: crear una carpeta de prueba, seleccionarla, volver y verificar ubicación recordada. Revocar permiso y repetir.
4. Verificar que al salir del editor no hay polling ni renderizado continuo en reposo.

## Pruebas locales

El modelo de archivos se compiló con Clang C++17 y ASan/UBSan; prueba con directorios y archivos temporales reales. Sintaxis de android_platform.cpp, android_entry.cpp y studio.cpp con cabeceras JNI host adaptadas a firma NDK y stubs de Android: no equivale a compilar con el NDK ni verifica las firmas Java en tiempo de ejecución. Las nueve pruebas de empaquetado usan APK sintéticos. No se ha generado APK real en este entorno.

## Hotfix 0.5.2-dev2

El run 50339154217 mostró un error de compilación en `file_picker.hpp:18`: libc++ devuelve componentes de ruta temporales, incompatibles con `auto&`. Se usa `const auto&` para aceptar tanto temporales como referencias. La lógica de validación se conserva. Se revisaron los demás usos de `std::filesystem` del proyecto. `versionCode` pasa de 8 a 9. Compilación Android real y pruebas en teléfono pendientes.
