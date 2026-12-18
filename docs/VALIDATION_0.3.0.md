# NDKEngine 0.3.0-dev1 — consolidación experimental

Base exacta: NDKEngine 0.2.0-dev1, paquete completo de la migración GDIEngine 0.8.45. Sin cambios en los modelos migrados ni en el renderizador de relleno NEON original. Se mantienen ARMv8-A, C++17, motor estático, O3 + Full LTO Release y NativeActivity sin DEX propio.

## Cambios

- `DisplayMetrics` (dp/sp) y `AdaptiveLayout`: altura fija en dp, margen exterior fijo, columnas de paleta en función del ancho, ancho de contenedores flexible y desplazamiento vertical. Studio usa una columna de hasta 720 dp y se ancla arriba; no hay zoom global por resolución. Es un catálogo adaptado, no un sistema de layout declarativo universal. Los tamaños visuales de controles son independientes del ancho de ventana, salvo límites físicos de espacio; los botones pueden tener ancho fijo o flexible. Se mantienen las filas de Studio de hasta 48 dp. Métricas objetivo: botón 40 dp de altura visual, área táctil 48 dp; checkbox y radio 20 dp, switch 40×24 dp, slider 16 dp de diámetro, icono 20 dp, pista 4 dp, fuente general 14 sp. Algunas filas y pestañas del catálogo conservan sus dimensiones de demostración anteriores.
- `TextService` desacopla el texto de la pintura C++. `NDKEngineAndroid` es un adaptador estático que llama vía JNI a Paint/Bitmap/Canvas públicos del sistema solo para rasterizar máscaras de texto. No distribuye fuentes, no añade DEX, usa la fuente predeterminada Regular de Android. UTF-8 a UTF-16, soporte de texto dibujable por Android, medida y línea base, caché de cadenas completas hasta 512 KiB de datos contabilizados (no es límite del proceso ni de memoria temporal del rasterizador), máximo 96 entradas. Composición de cobertura con NEON. Si JNI falla se conserva la fuente de diagnóstico original. Se usa escala de fuente lineal; escalado no lineal Android 14 y reflujo de textos largos requieren más trabajo. No hay editor Unicode completo.
- Rango doble independiente, captura del puntero, cancelación con restauración del slider, selección táctil de paleta, cierre de desplegables fuera de menú, diálogo modal, scroll vertical, navegación básica mediante Tab/D-pad, foco y estados mejorados. Campo numérico con botones +/-; no es una implementación del IME.
- Cálculo y posición del valor semicircular corregidos. Evita atan2 en arcos completos. Cachés liberadas al pausar o al recibir aviso de memoria. Redibujado parcial limitado a la banda de indicadores animados, respetando el rectángulo devuelto por ANativeWindow_lock; interacciones generales aún redibujan el cuadro completo. Animación a ~29 Hz solo con la página visible y foco, no en reposo.
- Studio guarda tema, valor, rango y perfil en directorio privado de la aplicación mediante archivo temporal + rename al pausar. Pestaña Info: RSS/PSS cuando se puede leer `/proc/self/smaps_rollup`, contadores y tiempo medio de dibujo, memoria de cachés, porcentaje de CPU de proceso durante última espera de eventos >=1 s (100% equivale a un núcleo ocupado; no CPU total del dispositivo). Métricas bajo demanda, sin hilo o servicio residente. No hay medición automática del tiempo de lanzamiento desde el sistema.
- Workflows separados y actualización de checkout/setup-java/setup-gradle/upload-artifact; pruebas Release con asserts activos. Nuevo benchmark de UI y prueba de display, artefactos ARM64 para teléfono. Se mantiene auditoría estricta de DEX, ELF ARM64 y alineación. Firma Release persistente opcional mediante secretos GitHub; Debug sigue con clave efímera por ejecución. El adaptador Android se exporta como biblioteca estática aparte.

## Validado localmente

- 24/24 binarios de modelos portátiles recompilados y ejecutados en Linux x64.
- Renderer: 3000 casos de referencia, usando **adaptador escalar exclusivo de pruebas** en Linux x64. No se ha ejecutado NEON en esta entrega.
- Graphics: composición de referencia, clipping, familias de iconos, caché, pintura, servicio de texto simulado y recorte de una sub-superficie; ASan/UBSan en Linux x64 con adaptadores escalares.
- Display: dp/sp, márgenes, columnas, scroll, UTF-8 válido e inválido, ASan/UBSan.
- Studio y adaptador JNI: comprobación sintáctica C++17 contra cabeceras de prueba para API Android y JNI del JDK; no es compilación NDK ni prueba de comportamiento JNI.

## Pendientes de validación en el teléfono / GitHub Actions

1. Build Android oficial, inspección de ambos APK, firma y alineación. Reinstalar Debug si cambió la clave; desinstalar elimina datos locales.
2. Audit ARM64 y benchmark ARM64. Comparar en mismas condiciones con los 28 MB observados en 0.2.0-dev1; no asumir disminución de RAM. Medir tiempos, CPU y consumo de memoria en primer plano/caché y Release firmado.
3. Revisar fuente real en Android (tildes, minúsculas, tamaño de fuente del sistema), densidades, rotación, barras del sistema, recorte de pantalla y gestos. Target 34 se conserva; no hay soporte completo edge-to-edge/insets para target >=35.
4. Validar sliders, toque múltiple, cancelación, teclado físico, desplegables, diálogo, desplazamiento, reanudación y redibujado parcial. Prueba de memoria prolongada para descartar fugas Android/JNI.
5. IME completo (composición, selección, pegar), accesibilidad/TalkBack y árbol semántico virtual; son funciones pendientes. También layout general para aplicaciones productivas, foco accesible completo, listas virtualizadas con scroll continuo, optimización de todos los caminos NEON, firma real y medición de arranque. No declarar 0.3.0 estable hasta validar estos puntos.

## Firma persistente (opcional)

No se genera ni sube una clave privada al repositorio. Conserva tu almacén JKS o PKCS12 en almacenamiento privado y una copia de seguridad segura. Desde Termux, autenticado con gh y situado en `~/ndke-git`, si ya tienes un almacén y alias:

```sh
base64 < "$HOME/ndke-release.jks" | tr -d '\n' | gh secret set NDKE_KEYSTORE_B64
gh secret set NDKE_KEYSTORE_PASSWORD
gh secret set NDKE_KEY_PASSWORD
gh secret set NDKE_KEY_ALIAS
```

Introduce contraseñas/alias en las solicitudes de gh, no en el chat ni en el código. El workflow firma Release después de retirar DEX y alinear. Si no hay secreto se conserva el artefacto Release sin firmar y Debug instalable. Una APK con firma diferente no actualizará una instalada previamente; solo desinstala si aceptas perder los datos. Protege las ramas con acceso a secretos. El secreto base64 debe caber dentro de los límites de GitHub. No configurar en repositorios no confiables.
