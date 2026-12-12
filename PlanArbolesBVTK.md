# Plan para visualizar árboles B con VTK

## Primera entrega

Crear un visor independiente que abra un árbol B pequeño de orden 3. Cada página se dibuja como una fila de celdas con sus claves. Las conexiones salen de los huecos entre claves y terminan en las páginas hijas. La raíz queda arriba y las hojas alineadas por nivel. El visor permite avanzar y retroceder por una secuencia de inserciones y borrados. El panel muestra la operación aplicada y el par de valor y referencia.

## Cambios por archivo

| Archivo | Cambio propuesto |
| --- | --- |
| `containers/containers/Trees/BTree/BTree.h` | Añadir `snapshot() const`. Reutilizar el patrón de recorrido de `printPage()` y tomar `m_mutex` una vez al inicio. |
| `containers/containers/Trees/BTree/BTreeSnapshot.h` | Definir una captura por valor con el orden, la raíz opcional y las páginas. Cada página guarda sus pares de valor y referencia y los índices de sus hijos en orden. |
| `visualizacion/TreeLayout.h` | Calcular la posición de cada página a partir de su ancho y del espacio que requieren sus subárboles. Centrar cada padre sobre el conjunto de sus hijos. |
| `visualizacion/TreeView.h/.cpp` | Dibujar celdas, claves, conexiones y panel con VTK. Usar una cámara 2D. Ajustar el encuadre inicial y conservar los controles de cámara entre pasos. |
| `visualizacion/tree_main.cpp` | Construir el árbol, ejecutar las operaciones mediante `push(value, ref)` y `remove(value, ref)` y guardar una captura tras cada operación. Conectar las flechas y el reinicio. |
| `CMakeLists.txt` y `README.md` | Añadir el objetivo `TreeVTK` junto a `GraphVTK`, aplicar `vtk_module_autoinit` a ambos y documentar su compilación y ejecución en `build-vtk`. |

Los índices de página son locales a cada captura. El visor formatea los valores y llama a VTK después de que `snapshot()` libera el bloqueo. Conservar los pares completos distingue claves duplicadas. Tomar una captura inicial vacía y luego una por operación permite retroceder sin ejecutar operaciones inversas. La primera entrega muestra el estado antes y después de cada operación. Los algoritmos de inserción, borrado y rebalanceo se conservan.

## Secuencia y comprobaciones

Empezar con un B clásico de orden 3. Insertar `10, 20, 30` con referencias distintas. Tras la tercera inserción, comprobar que la raíz contiene `20` y que sus hijos contienen `10` y `30`. Desde ese estado, borrar el par asociado a `10` y comprobar que el árbol vuelve a tener una única página con `20, 30`.

Añadir casos de captura vacía, una sola página y claves iguales con distinta referencia. Comprobar que los índices de hijo son válidos y preservan su orden. En la ventana, verificar que las cajas no se superponen, que cada conexión apunta al hijo correcto y que volver un paso recupera exactamente el estado anterior. Compilar las demos de consola y ejecutar la prueba gráfica existente de `GraphVTK`.

## Extensiones previstas

1. **B+ y B*.** Reutilizar la captura y el visor. Para B+, resolver los enlaces `next()` al terminar el recorrido, mientras las páginas todavía están protegidas por el bloqueo. Dibujar esos enlaces con flechas discontinuas y distinguir separadores internos de los registros de las hojas. Para B*, usar una secuencia que produzca redistribución entre hermanos y división de dos páginas en tres. Obtener los escenarios de pruebas o demos cuando sus secuencias sean adecuadas.
2. **Búsqueda animada.** Registrar el descenso en el punto donde la búsqueda elige la posición y el hijo. Usar la misma lógica de comparación que emplea cada variante y comprobar el recorrido tanto para una clave presente como para una ausente.
3. **Rebalanceo animado.** Emitir eventos en las llamadas efectivas a `split`, `borrow`, `merge` y `redistribute`, y cuando cambia la raíz. Registrar qué páginas y claves se afectaron. Si una operación mantiene páginas temporalmente fuera del árbol, registrar esos datos aparte y capturar el árbol solo cuando sus enlaces sean recorribles. Guardar eventos durante la mutación y reproducirlos con el bloqueo liberado.

Cada extensión se puede implementar después de validar el visor estático. No se requiere modificar `BTreePage.h`, `BPlusPage.h` ni `BStarPage.h` para la primera entrega.
