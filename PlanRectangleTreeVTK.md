# Plan de implementación del Rectangle Tree y su vista VTK

Propongo un R-tree clásico de dos dimensiones con rectángulos alineados a los ejes. La primera entrega debe permitir insertar datos y consultar una región desde consola sin instalar VTK. Después se incorporan el borrado y la visualización.

## 1. Reutilización y límites

| Pieza del proyecto | Decisión |
| --- | --- |
| `types.h` y `containers/GeneralNode.h` | Mantener `Ref` y usar `GeneralNode<Rectangle>` en las hojas. |
| `BTreePage.h` | Adoptar la reserva de una entrada adicional para desbordamiento y la propiedad de los hijos por página. Crear una página espacial propia. |
| `BStarTree.h` | Seguir la inserción recursiva que repara desbordamientos al regresar. En un R-tree cada entrada interna describe exactamente un hijo y varias regiones pueden solaparse. Las claves ordenadas y los separadores de B* no sirven para elegir las ramas. |
| `containers/Container.h` | Empezar con una clase independiente. La base exige un comparador y declara `push` y `remove` virtuales con retorno `void`. Si se necesita integración polimórfica, añadir un adaptador que delegue en las operaciones booleanas. |
| `BTreeSnapshot.h` y `visualizacion/TreeLayout.h` | Seguir el patrón de copia por índices y reutilizar directamente `layoutTree` para la vista jerárquica. |

Usar cabeceras con Doxygen, miembros `m_`, métodos en camelCase y `size_t` para tamaños e índices. Usar `double` para coordenadas, áreas y posiciones VTK para evitar conversiones explícitas. Mantener las referencias como `Ref`. Usar bucles para elegir y repartir entradas. Para resultados y copias de visualización basta con `std::vector`, ya presente en el proyecto.

## 2. Geometría y contrato público

Crear `containers/containers/Trees/RectangleTree/` con `Rectangle.h`, `RectanglePage.h`, `RectangleTree.h` y, en la etapa visual, `RectangleTreeSnapshot.h`.

En `Rectangle.h` definir `xMin`, `yMin`, `xMax`, `yMax` y las operaciones `valid`, `area`, `contains`, `intersects`, `merged` y `enlargement`. La ampliación es el área de la envolvente conjunta menos el área original.

Propuesta inicial para la API de `RectangleTree`

```cpp
using Node = GeneralNode<Rectangle>;

explicit RectangleTree(size_t capacity = 4);
bool push(const Rectangle& rect, Ref ref);
bool remove(const Rectangle& rect, Ref ref);
bool contains(const Rectangle& rect, Ref ref) const;
bool search(const Rectangle& region, std::vector<Node>& results) const;
size_t size() const;
bool empty() const;
void clear();
```

- Aceptar coordenadas finitas y ordenadas, incluidos puntos y segmentos. El contacto por borde o esquina cuenta como intersección.
- Identificar un registro por el par exacto de rectángulo y referencia. Permitir geometrías iguales con referencias distintas. Rechazar el par repetido mediante búsqueda exacta antes de insertar.
- Devolver `false` ante geometría inválida, inserción duplicada o borrado inexistente, sin modificar el árbol. Limpiar la salida al entrar a `search`. Una consulta válida sin coincidencias devuelve `true` y una salida vacía.
- Documentar que el orden de resultados depende del recorrido. Estos booleanos cubren errores de operación habituales. No prometer que una reserva de memoria nunca pueda fallar.

## 3. Páginas, inserción y consulta

1. En `RectanglePage.h`, distinguir hojas con registros y páginas internas con pares de envolvente mínima y puntero a hijo. Reservar espacio para `M + 1` entradas. Usar capacidad máxima `M` de al menos 3, ajustando valores menores a 3, y mínimo `M / 2` con división entera fuera de la raíz. Una raíz interna requiere al menos dos hijos.
2. Hacer que cada página libere sus hijos y que el árbol libere la raíz. Al transferir una rama, desvincularla de la página de origen. Deshabilitar la copia hasta implementar copia profunda.
3. Insertar en la rama de menor ampliación. Desempatar por menor área, luego por menor ocupación del hijo y finalmente por posición. Al regresar, recalcular la envolvente del hijo y agregar la nueva rama si hubo división.
4. Para la división cuadrática, elegir las dos semillas con mayor área conjunta desperdiciada, calculada como área de la envolvente menos la suma de ambas áreas. Inicializar con el primer par, pues el resultado puede ser negativo. Elegir luego la entrada con mayor diferencia absoluta entre ampliaciones y asignarla al grupo que crezca menos. Desempatar por área y cantidad de entradas. Si un grupo necesita todas las restantes para alcanzar el mínimo, asignárselas. Si se divide la raíz, crear otra con dos hijos.
5. Para `search`, recorrer **todas** las ramas cuya envolvente intersecte la región. En hojas comprobar cada registro. Para `contains` y `remove`, seguir las ramas que contengan el rectángulo completo y comprobar el par exacto en hojas.

**Primera entrega verificable.** Añadir `demos/DemoRectangleTree.cpp` y registrarlo siguiendo `demos/Demos.h` y `main.cpp`. Con capacidad 4, insertar cinco registros y comprobar la primera división. Incluir una consulta con coincidencias en dos ramas y otra sin resultados.

## 4. Borrado y validación

Eliminar el par en la hoja y remontar hacia la raíz. Recalcular las envolventes de las páginas que continúan en el árbol. Si una página queda bajo el mínimo, separarla y reunir sus registros de hoja antes de liberarla. Contraer la raíz de un solo hijo y liberar una raíz vacía. Reinsertar los registros reunidos mediante una rutina interna que no incremente el contador global. El tamaño total debe disminuir exactamente en uno.

Esta variante simplifica la propiedad de memoria. Puede costar más que reinsertar ramas completas en su nivel original. Dejar esa optimización para una segunda versión.

Ampliar la demo de consola con borrados que reduzcan la ocupación de una página, contracción de la raíz y reinserción tras vaciar el árbol. Verificar la ocupación, la profundidad uniforme de las hojas, las envolventes de los hijos y el total de registros.

## 5. Visualización modular

El flujo de datos será `RectangleTree → snapshot() → RectangleTreeSnapshot → RectangleTreeView`. El controlador ejecutará las operaciones y entregará una copia actualizada a la vista. Ninguna cabecera del árbol incluirá VTK.

| Archivo | Responsabilidad |
| --- | --- |
| `RectangleTreeSnapshot.h` | Copiar la raíz opcional y las páginas en `pages`. Cada página tendrá `entries` y `children` compatibles con `layoutTree`. En ramas, la entrada de índice i describe al hijo i. En hojas, cada entrada incluye su referencia. No exponer punteros del árbol. |
| `visualizacion/RectangleTreeView.h` y `.cpp` | Dibujar en el plano XY con cámara paralela. Mostrar registros con sus referencias, envolventes por nivel y la consulta con sus coincidencias. Representar puntos y segmentos de forma visible. |
| `visualizacion/rectangle_tree_main.cpp` | Controlar la demo, las consultas y la actualización de la vista. Compartir los datos de ejemplo con consola. |
| `CMakeLists.txt` | Añadir el ejecutable `RectangleTreeVTK` siguiendo `TreeVTK`, con C++23 y `vtk_module_autoinit`. |

Priorizar la vista espacial. Después añadir un segundo panel con `layoutTree(snapshot)` y usar el mismo color para una página y su envolvente. Para mostrar las ramas visitadas, permitir que la búsqueda registre opcionalmente su recorrido en datos simples. Evitar duplicar el algoritmo en la vista.

**Criterio de cierre.** Ejecutar la demo de consola con `main RectangleTree` y un `RectangleTreeVTK --smoke-test` que renderice el árbol vacío, una división, una consulta y un borrado sin iniciar el bucle interactivo. Comprobar que la vista se actualice sin conservar actores de registros eliminados.
