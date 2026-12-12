# Visualización de grafos y A* con VTK

## Experiencia propuesta

Abrir GraphVTK.exe muestra la cuadrícula completa antes de iniciar A*. La cámara 2D incluye a K. Cada vértice lleva su nombre y cada arista su peso. El panel indica escenario, origen, destino, paso, vértice actual, g, h, f y número de expansiones. Al terminar muestra el camino y su costo o «Sin camino».

| Control | Acción |
| --- | --- |
| 1, 2, 3, 4 | Cuadrícula, copia modificada, bosque de expansión mínima de Prim y línea bipartita |
| Clic izquierdo | Elegir origen y luego destino. El primer clic invalida la traza anterior |
| Espacio | Iniciar, pausar o continuar |
| Flechas derecha e izquierda | Avanzar o retroceder una expansión en pausa |
| R | Volver al grafo inicial conservando los extremos |
| + y - | Cambiar la velocidad |

Usar A e I por defecto en la cuadrícula y A y D en la línea. Cambiar de escenario detiene la reproducción, limpia la selección previa y ajusta la cámara. La primera versión trabaja con grafos ya construidos. La edición en vivo queda fuera del alcance.

## Orden de implementación

### 1. Validar la compilación en Windows

- Crear CMakeLists.txt en la raíz con un ejecutable GraphVTK de C++23 y fuentes explícitas de visualizacion/. Mantener main.cpp, el Makefile y la ejecución de main.exe Graph. El Makefile incluye demos/*.cpp automáticamente, por lo que ningún archivo de esa carpeta debe depender de VTK.
- Comprobar CMake y una instalación de VTK 9 para C++ compatible con el compilador y arquitectura elegidos. El proyecto usa g++ UCRT64. Si se usa un paquete de MSVC, compilar el visor con MSVC y comprobar primero que admite los encabezados del proyecto.
- Usar find_package(VTK REQUIRED COMPONENTS CommonCore CommonDataModel FiltersSources InteractionStyle RenderingCore RenderingFreeType RenderingOpenGL2), target_link_libraries y vtk_module_autoinit. Configurar VTK_DIR si CMake no encuentra VTKConfig.cmake. Verificar que las DLL estén disponibles al ejecutar.
- Probar una ventana con un punto, una etiqueta y un temporizador antes de integrar los grafos. Documentar en README.md los comandos validados para configurar, compilar y ejecutar.

### 2. Reutilizar los escenarios

- Extraer de demos/DemoGraph.cpp a demos/GraphExamples.h los tipos Punto y Grafo, Euclidiana y CrearCuadricula. Usar un espacio de nombres propio y funciones inline. Compartir también las fábricas de la copia sin E y sin C–F, del árbol y de la línea. Conservar las pruebas e impresiones de consola.
- Crear visualizacion/GraphSnapshot.h con una función genérica que reciba el grafo y funciones para obtener etiqueta y posición. Bajo un único readLock(), recorrer vertexCount(), vertexAt(i) y adjacency(). Copiar los datos por valor y liberar el bloqueo antes de dibujar.
- Asociar cada Ref a un índice visual denso. Guardar cada arista una vez mediante el par ordenado de IDs. Incluir los vértices sin vecinos. Si faltan coordenadas o todas coinciden, usar distribución circular solo para dibujar. Conservar la heurística original o usar cero cuando no haya una estimación admisible.
- El visor conserva una copia estable del escenario para que la imagen y la búsqueda correspondan al mismo grafo. No modificar UndirectedGraph.h ni GraphAlgorithms.h.

### 3. Instrumentar containers/containers/Graphs/AStar.h

Conservar la firma de cuatro argumentos, PathResult y Dijkstra. Delegar en una sobrecarga con un quinto argumento observador. La interfaz original pasa un observador vacío. Usar la misma implementación del algoritmo para ambas rutas.

| Evento | Punto de emisión | Datos |
| --- | --- | --- |
| Inicio | Al insertar el origen | ID, g = 0, h, f |
| Expansión | Tras descartar entradas antiguas y aumentar expanded, incluso para la meta | ID y contador |
| Mejora | Al actualizar un vecino e insertarlo en el heap | ID, padre, g, h, f y estado anterior para distinguir reaperturas |
| Fin | En el controlador, al recibir PathResult | found, cost, path y expanded |

Calcular h una vez por inserción y reutilizarla. Emitir IDs externos con getRef() del vértice. Al leer PathResult.path, el ID está en getValue(). Validar los extremos antes de iniciar para distinguir una selección inválida de un destino inaccesible.

Durante aStar el observador solo acumula eventos en memoria. Evitar volver a tomar readLock(), llamar a VTK o introducir esperas. La búsqueda se calcula completa antes de reproducirla. Para grafos grandes medir la latencia inicial y la memoria de la traza antes de considerar ejecución en segundo plano.

### 4. Dibujar y reproducir

- visualizacion/GraphView.h y GraphView.cpp crean vtkRenderer, vtkRenderWindow y vtkRenderWindowInteractor con proyección paralela. Agrupar líneas en vtkPolyData con colores por celda. Para los ejemplos pequeños usar un disco por vértice y asociar su actor al ID para vtkPropPicker. Usar vtkBillboardTextActor3D para nombres y pesos y vtkTextActor para el panel. Excluir textos y aristas de la selección.
- Mostrar gris para pendientes, azul para frontera, naranja para el actual, violeta para cerrados y verde para el camino final. Marcar origen y destino con anillos y letras independientes. Resaltar las aristas que mejoran un costo durante el paso. Actualizar colores y textos sin reconstruir la escena.
- visualizacion/Playback.h agrupa cada expansión con las mejoras hasta la siguiente. Mantener un estado inicial y un paso final para el resultado. Al retroceder, reconstruir desde el inicio hasta el paso solicitado. Una reapertura devuelve el nodo a la frontera y sustituye su padre. El contador mide expansiones, incluso si se repite un ID.
- visualizacion/main.cpp conecta escenarios, selección, búsqueda y reproducción. Usar un único temporizador repetitivo y eventos de teclado y ratón. Empezar con 500 ms por expansión. Renderizar solo tras cambios y detener el avance al finalizar. Evitar sleep y bucles de espera.

## Pruebas de aceptación

Crear tests/GraphPlayback.cpp y registrarlo con CTest. Probar la captura y la reproducción sin abrir ventanas.

| Caso | Resultado esperado |
| --- | --- |
| Cuadrícula | 10 vértices, 13 aristas únicas, K aislado y diagonal A–E de peso 3 |
| A → I | Costo 7 por A–E–F–I o A–E–H–I. Resaltar la ruta que devuelva A* |
| A → K | Sin camino y sin restos de una ruta anterior |
| A → A | Costo 0, un vértice y una expansión |
| Copia modificada | 9 vértices, 7 aristas, sin E ni C–F. A → I cuesta 8 |
| Línea | Cuatro posiciones distintas pese a las coordenadas por defecto |
| Reapertura | Usar S–A=3, S–B=1, B–A=1, A–T=3 y h(B)=4, resto cero. A se expande dos veces y el costo final es 5 |

Comparar found, cost, path y expanded con y sin observador. Contrastar el costo con Dijkstra en casos alcanzables. Verificar que avanzar, retroceder y volver a avanzar produce el mismo estado. Probar manualmente selección, pausa, velocidad, reinicio, cambio de escenario y cierre. Compilar y ejecutar también la demo de consola sin VTK.

Referencias de VTK para [compilación y renderizado](https://examples.vtk.org/site/Cxx/GeometricObjects/Sphere/) y [temporizadores](https://examples.vtk.org/site/Cxx/Utilities/Timer/).
