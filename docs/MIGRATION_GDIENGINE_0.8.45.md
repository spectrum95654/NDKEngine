# Migración integral — NDKEngine 0.2.0-dev1

Autor: Abel Elias Ledo Amachi. Base Android: b1ce8f74b7f88bf2781d6b62c6e89bc59b2e90e6. Referencia GDIEngine: 2dbad3b96d9af36699a39d45be4d1020322baf56 (v0.8.45).

Esta versión concentra en una sola entrega la capa de modelos portátiles y una primera implementación Android de gráficos, iconos y controles. **No equivale todavía a una sustitución funcional 1:1 de todas las APIs Win32.** No se copian HWND, HDC, GDI, SSE2, servicios ni controladores Windows al motor. La API Android continúa siendo ARMv8-A + NEON y C++17. No se añade una ruta escalar de producción; los bucles de cola y píxel son necesarios para regiones pequeñas. Los 31 encabezados portátiles conservan el espacio de nombres `gdi_engine` para mantener sus pruebas y semántica originales; sus nombres históricos no implican enlace a GDI.

## Inventario de módulos del motor de origen

| Módulo | Estado en esta entrega |
|---|---|
| controls | Modelos y pintura de botón, check, radio, switch, slider, rango; no equivalencia completa de widgets de Windows |
| chart | Modelo de históricos y primera pintura de líneas y barras; pendiente adaptar todos los modos |
| predator_icons | Geometrías de módulo, ventilación, RGB, potencia, perfiles y OSD; algunas composiciones se adaptan |
| predator_widgets | Modelos de tarjetas/distribución, catálogo básico; widgets especializados de hardware pendientes |
| color_picker | Modelo RGB/HSV, paleta; editor HSV/HEX interactivo pendiente |
| curve | Modelo original, trazos y gráfica; edición de nodos pendiente |
| list_icons | Catálogo original de 17 iconos, recorte monocromo en CircleCheck |
| list_widgets | Modelos y pintura de lista, selección y desplazamiento en Studio; variantes avanzadas pendientes |
| fonts | Se conserva fuente diagnóstica 5x7; rasterización Unicode y fuente Regular del sistema pendientes |
| options | Modelos de layout, botones y opciones; páginas de configuración completas pendientes |
| panel | Panel y marco suavizado |
| toast | Aviso dibujado dentro de la app; temporización/cola/servicio Android pendiente |
| tray | Sin equivalente directo a bandeja Win32; evaluar notificación Android opcional sin servicio residente |
| window | NativeActivity, ciclos de ventana, densidad y reanudación; marco de escritorio no aplicable |
| scrollbar | Modelo y pintura, gesto de desplazamiento de lista en Studio; arrastre directo de thumb pendiente |
| dropdown | Modelo, pintura, selección y desplegable de tres opciones en Studio |
| dialog | Modelo, pintura y diálogo modal demostrativo; composición general y accesibilidad pendientes |
| action_buttons | Geometrías de acción y botón con estados básicos; paletas/roles completos pendientes |
| popup | Modelos de posición y desplegable interno; popup genérico, anclaje y clipping avanzado pendientes |
| input | Modelos numéricos y pintura de campo; IME, selección, edición Unicode y portapapeles pendientes |
| tooltip | Sin tooltip automático; falta API equivalente de ayuda accesible si se necesita |
| widgets | Pintura de progreso (cuatro formas), seis indicadores de carga, pestañas, selección de color, avisos; comportamiento completo pendiente |
| grid | Modelo y pintura de matriz; edición, cabeceras y scrolling multidireccional pendientes |

## Diseño e integración

- `renderer.hpp` y `renderer.cpp` originales intactos. `Graphics` añade máscaras de cobertura RGBA, figuras suavizadas, líneas y arcos. Las esquinas muestrean 4x4, y los interiores usan el relleno NEON existente. Los trazos utilizan el modelo de cápsula de GDIEngine. La composición de cobertura usa ocho píxeles RGBA por iteración NEON, y mezcla con el destino real.
- `IconWorkspace` reutiliza el caché limitado de máscaras del motor original (128 KiB de cobertura, 32 entradas). La rasterización usa 16 bits de muestras por píxel durante un fallo de caché; sin búfer permanente de sobremuestreo. Se liberan máscaras en TERM_WINDOW y LOW_MEMORY. Las geometrías básicas, listas y gran parte de Predator provienen de la fuente original; otras se adaptan. OSD de batería usa nivel ilustrativo fijo; no controla hardware.
- `UI` es una capa de pintura inmediata. La aplicación posee su estado, y Studio demuestra la interacción táctil. No se implementa aún un árbol general de controles ni accesibilidad/IME. La fuente 5x7 continúa como diagnóstico. Los modelos históricos no quedan automáticamente conectados a todas las pinturas.
- Studio ofrece UI, ICONS, DATA y MORE. Usa dp como referencia y reduce escala si la ventana no admite el catálogo completo. La animación solo se activa a petición del usuario, en MORE, con foco; el resto espera eventos. Se redibuja el framebuffer completo al invalidar, no se presume redibujado selectivo ni igualdad de píxel con GDIEngine.
- Se mantiene pipeline APK sin DEX, lib estática, ARM64, O3 + LTO, empaquetado alineado y verificación. Release se entrega sin firma; Debug usa la clave efímera del workflow original. Para actualizar una instalación Debug anterior quizá haya que desinstalarla (se pierden datos locales de esa app) o establecer clave persistente. No se cambia el ID de aplicación.

## Validación de esta entrega

24 ejecutables de pruebas portátiles originales: PASS en Linux x64 (GCC C++17, asserts habilitados). `coverage_composition_tests.cpp` de SSE2 se reemplaza por `graphics_tests.cpp`, con comparación de 65 536 pares de canales y 17 niveles, clipping, guards, caché, familias de iconos y controles. La suite nueva pasó en Linux x64 con ASan/UBSan usando copias temporales escalares solo para el entorno de pruebas; esas copias no se incluyen. Intrínsecos de la composición compilaron a objeto AArch64 con Clang freestanding; Studio superó verificación de sintaxis contra declaraciones simuladas de las interfaces Android. **Falta ejecutar el conjunto real en Termux ARM64, compilar con Android NDK, instalar, medir RAM/CPU y probar todos los controles.** No se ha realizado benchmark de la nueva capa ni afirmado equivalencia de prestaciones.

```sh
cd /storage/emulated/0/NDKEngine
cmake -S . -B "$HOME/ndke-build/v020" -G Ninja -DCMAKE_BUILD_TYPE=Release -DNDKE_BUILD_STUDIO=OFF
cmake --build "$HOME/ndke-build/v020" --parallel 4
ctest --test-dir "$HOME/ndke-build/v020" --output-on-failure
```

El audit ARM64 ejecuta los 26 tests (renderer, graphics y 24 modelos) en Release y sanitizers. El benchmark mantiene su workflow independiente y ahora también genera el ejecutable de pruebas gráficas Android. El APK debe validarse nuevamente por el workflow build.
