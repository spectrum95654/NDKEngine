# Hoja de ruta propuesta — NDKEngine

## 0.1.0-dev1: primer ensayo
- Renderer CPU directo sobre ANativeWindow, sin superficie virtual adicional.
- Escalar vs NEON, pruebas host y binarios de test para dispositivo.
- Studio mínimo y empaquetado ARM64 por CI.
- Sin elección definitiva de backend.

## Próximos pasos, sujetos a resultados
1. Ejecutar build de GitHub, instalar Debug en Mi 9T Pro, comprobar rotación, multitáctil, suspensión, reanudación, pérdida de superficie y log de frames.
2. Medir PSS, memoria privada, utilización CPU y energía; evitar comparar RSS directamente con Windows. Repetir mediciones en condiciones térmicas comparables.
3. Ensayar framebuffer vs Canvas (puente pequeño JNI si es necesario) con escenas idénticas, controlando resolución, stride, número de operaciones, costo de presentación y frecuencia real; comparar memoria y energía.
4. Adoptar backend después de resultados medidos. Implementar tipografía Unicode/IME y accesibilidad de Android; estudiar fuente del sistema mediante APIs públicas.
5. Añadir controles reutilizables, iconos vectoriales, enfoque táctil, listas virtualizadas, scroll, clipping por región e insets.
6. Test de 16 KiB, compatibilidad de versiones, granularidad modular real y auditoría de recursos.
7. Integración posterior con GitHubManagerNative sin portar Win32/GDIEngine.

## Referencias
- https://developer.android.com/ndk/guides/concepts
- https://developer.android.com/ndk/reference/group/a-native-window
- https://developer.android.com/build/releases/agp-8-7-0-release-notes
- https://developer.android.com/guide/practices/page-sizes

## Consolidación 0.3.0-dev1

Los puntos de tipografía, layout, controles y auditoría se entregan juntos como desarrollo experimental. Consultar `VALIDATION_0.3.0.md` para distinguir implementación inicial de validación y pendientes de integración. La siguiente revisión depende del resultado real de GitHub Actions y las pruebas de Studio, no de una división artificial en versiones 0.2.1/0.2.2/0.2.3.

## 0.5.0-dev1

Se incorpora base de aplicación y puente Android. Consultar `VALIDATION_0.5.0.md` para la auditoría de los 42 puntos aprobados; quedan pendientes integración/validación en Android, edición inline si necesaria, accesibilidad virtual, insets completos, energía y optimización de daño/scroll según pruebas reales.

## 0.5.1-dev1

Retirada del DEX propio. Validar en Android los servicios JNI portados, el cierre del editor, almacenamiento/Keystore y la ausencia de DEX en los APK de CI. SAF con nueva autorización y permisos dinámicos con callback permanecen pendientes en esta arquitectura. Ver `VALIDATION_0.5.1.md`.

## 0.5.1-dev2

Hotfix de compilación JNI NDK r28; repetir CI y validar en dispositivo. No cambia el alcance funcional de dev1.

## 0.5.2-dev1

Edición de texto en campo con ventana de tamaño del control y explorador de rutas local. Pendiente probar posición, composición IME, cierre y permisos reales en Android; SAF con nuevas URI continúa no disponible sin puente de callbacks. Ver `VALIDATION_0.5.2.md`.
