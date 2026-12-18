# NDKEngine 0.5.6 — SplitView y rasterizado

Base: 0.5.5. El separador conserva el punto de contacto al empezar el arrastre, no salta al centro del dedo y solo invalida su área cuando cambia la posición en píxeles. Al cancelar recupera la proporción inicial. El repintado parcial depende de la región que Android devuelve en ANativeWindow_lock: puede ampliarse; no se promete una región fija ni fluidez medida en el teléfono. No se añade polling, ni se modifica NEON ni el enlace estático.

El relleno par-impar de polígonos calcula y ordena intersecciones por subfila y bloque de hasta 512 píxeles, en lugar de recorrer todos los segmentos por cada muestra. Conserva las 16 muestras por píxel y el mismo source-over. Usa espacio temporal acotado en pila (aprox. 33 KiB), no heap. El benchmark de UI añade gradientes lineal/radial/angular y polígono Bézier 4x4. No se modifica el algoritmo de gradientes.

Validación local: 36/36 CTest Release x86_64, mediante copia temporal con renderer y coverage escalares y sin flag ARM; 101 comparaciones de polígonos con la versión de referencia, incluyendo recorte, auto-intersecciones, transparencia, stride con padding y cruce de bloque de 512; pruebas de arrastre horizontal/vertical y ausencia de salto; 9/9 pruebas sintéticas de empaquetado; sintaxis Studio C++17 con cabeceras Android simuladas. No se ha compilado APK ni ejecutado ARM64 real.

Una ejecución local comparable con las mismas dimensiones y benchmark (100 repeticiones): Bézier 55.4708 ms/op con el rasterizador 0.5.5 frente a 1.87001 ms/op con 0.5.6 (~29.7x). No representa un cuadro completo ni el rendimiento NEON. Otras cifras de benchmark no son conclusivas con una sola ejecución.

Pendientes: validar arrastre en Android, comprobar región real durante el arrastre, medir memoria y tiempos en el mismo escenario; nuevos controles aprobados (TreeView, CodeView, selectores, etc.) quedan para fases posteriores. No se cambia el tratamiento de barras del sistema en esta entrega.
