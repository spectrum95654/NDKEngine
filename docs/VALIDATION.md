# Validación local — 2026-12-18

- GCC 14, Linux x86_64: compilación C++17 Release con -O2 -Wall -Wextra -Wpedantic; pruebas correctas.
- 3000 casos aleatorios reproducibles de rectángulos y esquinas; verificación de guardas y stride, RGBA, recorte negativo, límites extremos y glifos.
- ASan+UBSan: correcto con ASAN_OPTIONS=detect_leaks=0. LeakSanitizer no pudo ejecutarse en el entorno bajo ptrace; no se afirma ausencia de fugas.
- UBSan independiente: correcto.
- YAML y XML: parseo local correcto, no equivale a ejecución de workflows ni compilación de manifest.
- Microbenchmark host: se ejecutó correctamente; no representa ARM64 ni rendimiento de presentación real.
- El ramo Auto en host x86 usa fallback escalar. La igualdad NEON real está pendiente de ejecutar ndke_device_tests en dispositivo.
- GitHub Actions, Android NDK, APK y experiencia táctil: pendientes. No hay toolchain Android instalado localmente.

### 0.2.0-dev1
Ver `MIGRATION_GDIENGINE_0.8.45.md` para resultados locales y límites de la validación. Ejecutar las 26 pruebas en ARM64 antes de validar el APK. Los resultados históricos de v0.1.0 no se atribuyen a la nueva capa UI.
