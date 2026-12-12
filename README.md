# 2026-II-CS-UNI-CC0E5-AEDAv

## Visualizador de grafos con VTK en Windows

El visor se compila por separado. Las demos de consola siguen usando el Makefile.

En la terminal MSYS2 UCRT64, con GCC instalado, preparar las dependencias una sola vez.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-{cmake,ninja,vtk,eigen3,nlohmann-json}
```

Desde PowerShell en la raíz del proyecto, con `C:\msys64\ucrt64\bin` en el PATH, ejecutar

```powershell
cmake -S . -B build-vtk -G Ninja
cmake --build build-vtk
.\build-vtk\GraphVTK.exe
```

La ventana abre la demostración de A* en un mapa de 24 × 15 con un obstáculo
y 333 vértices transitables.
Pulsa espacio para reproducir o pausar A*, las flechas para cambiar de paso y
R para regresar al inicio. Haz clic en dos vértices para elegir origen y destino.
Arrastra con el botón izquierdo para rotar la cámara.
Usa + y - para ajustar la velocidad de reproducción.

El visor colorea la frontera en azul, el vértice actual en
naranja, los cerrados en violeta y la ruta final en verde.

Cada arista conecta vecinos horizontales o verticales y cuesta 1.
A* usa la distancia Manhattan. Con los extremos iniciales, obtiene un camino
de costo 22 que pasa por la abertura del obstáculo.

Con una sesión gráfica, ejecuta `.\build-vtk\GraphVTK.exe --smoke-test` para
comprobar el mapa, el resultado de A*, los gestos de cámara y los eventos
del temporizador.

## Visualizador de árboles B, B+ y B*

Con la misma configuración de CMake, compila y abre el visor.

```powershell
cmake --build build-vtk --target TreeVTK
.\build-vtk\TreeVTK.exe
```

Usa las pestañas superiores o **F1**, **F2** y **F3** para cambiar de árbol
en la misma ventana. Cada variante conserva su propio historial y selección.

La pestaña **B** empieza con un árbol vacío de orden 3. Pulsa **→** para insertar
10, 20 y 30 en pasos sucesivos. Al insertar 30, la página se divide y 20 sube
a la raíz. El paso siguiente borra 10 y el árbol vuelve a una sola página.
Pulsa **←** para retroceder o **R** para volver al inicio.

**B+** usa orden 3 y muestra los enlaces entre hojas con flechas verdes.
Para borrar un registro, elige su celda en una hoja. **B*** usa orden 4
y su secuencia muestra cómo quedan las páginas tras redistribuir, dividir
o fusionar.

Para editar el árbol, escribe un entero y pulsa **Enter**. Cada inserción
recibe una referencia distinta, incluso si la clave se repite. Para borrar
una entrada, selecciona su celda con el ratón y pulsa **Supr**. Editar desde
un paso anterior conserva lo ocurrido hasta ese punto y reemplaza los pasos
posteriores. Para empezar con tus propias claves, vuelve al paso vacío con **R**.

Para animar una búsqueda, escribe la clave y pulsa **B**. El visor busca en
el paso del historial que está a la vista. La página actual se pinta de amarillo,
las ya visitadas de azul y la clave encontrada de verde. Durante la búsqueda,
**Espacio** pausa o reanuda, **← / →** recorre las páginas y **Esc** vuelve
a los controles del historial. En B+ la coincidencia debe estar en una hoja.
Para buscar una entrada exacta, escribe la clave, pulsa **Tab**, escribe su
referencia y pulsa **B**. Con el campo **Ref** vacío, la búsqueda acepta
cualquier referencia asociada a la clave.

`.\build-vtk\TreeVTK.exe --smoke-test` dibuja los pasos de las tres variantes
y comprueba la edición de claves repetidas, los enlaces de B+ y el cambio
de pestaña, además de las búsquedas con claves presentes y ausentes.
