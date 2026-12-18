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
