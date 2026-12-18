# NDKEngine 0.5.3-dev1 — Explorador

- 58–70: iconos vectoriales por extensión, barra de acciones, accesos a raíz/Download/Documents, búsqueda por nombre (no recursiva, comparación ASCII sin distinción de mayúsculas), tamaño/fecha, menú de orden, directorios primero, selección, truncado UTF-8 aproximado, estados de carga/vacío, archivos ocultos, temas. Ruta interactiva: raíz y carpeta superior, no selección individual de cada segmento.
- 71: `paint_file_picker` independiente de Studio. La aplicación aún gestiona el flujo de permisos, tareas, texto y confirmación mediante los identificadores de acción.
- 72: renderizado por eventos y caché de iconos existente. El selector redibuja la vista completa al cambiar (no por regiones).
- Pruebas: modelo de archivos con Clang ASan/UBSan; vista e iconos con ASan/UBSan, enlazados a los objetos de renderizado escalar de pruebas host anteriores; 18 combinaciones de tamaño y menú en ambos temas. Sintaxis Studio con cabeceras Android simuladas; 9 pruebas de empaquetado sintético. No se realizó compilación con NDK ni prueba en Android.
- La búsqueda, filtro y nueva carpeta abren una fila editable de ancho completo: tocar el campo para editar.
- Sin cambios al puente JNI, permisos, manifiesto ni renderizador NEON.

## dev2 — Atrás del sistema
El manifiesto desactiva el modo predictivo de la actividad; se usa KEYCODE_BACK de compatibilidad, consumiendo DOWN y UP para navegación interna y respetando cancelación. En el selector: editor, menú, cancelar lectura, carpeta superior, cerrar en raíz. El modelo y la navegación se prueban con `picker_back_tests.cpp`. La recepción del gesto real, IME y comportamiento de la ROM requieren una prueba en dispositivo. versionCode 11. Sin Java/DEX añadido.
