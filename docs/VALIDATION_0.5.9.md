# 0.5.9 — controles técnicos, entrega parcial de 97–128

Base 0.5.8. Sin dependencias nuevas. Las APIs de pintura no asignan memoria propia; UI y servicio de texto pueden usar sus cachés existentes.

97: texto por segmentos con rectángulos del llamador, no composición tipográfica automática. 98: chips mediante botones, sin eliminación integrada. 99–100: pintura de pasos e historial. 101: modelo de índice, sin gesto de carrusel integrado. 102: reutilizar UI::tabs. 103: pintura de selector numérico, sin gesto integrado. 104: estrellas, selección a cargo del host. 105: reutilizar UI::range. 106: reutilizar ImageViewport y Transform2D; canvas general pendiente. 107: nodos y enlaces rectos, edición pendiente. 108–112: pintura polar, radar, dispersión, histograma y cascada; ejes y leyendas avanzados pendientes. Dispersión recibe X normalizada, polar recibe grados, histograma recibe frecuencias ya calculadas. 113: modelo de movimiento de parada, editor completo pendiente. 114: pintura de manejadores y curva cúbica, selección por proximidad; arrastre a cargo del host. 115: regla. 116: geometría de minimapa, host dibuja contenido.

117–128: se conservan scanlines, cobertura, cachés, presupuesto por capa, regiones de daño y workflows existentes. No se implementó nueva vectorización NEON, atlas, VSync, reducción global de overdraw ni benchmark exhaustivo en esta entrega. No se declaran cerrados estos puntos. Studio añade muestras estáticas, no controles interactivos completos. No se ha validado la compilación de Studio Android.

Validación: compilación y 39 pruebas CTest en copia temporal x86 escalar (renderer y coverage sustituidos únicamente en esa copia). Producción conserva ARM64 NEON. No hay medición de rendimiento ni APK real. 
