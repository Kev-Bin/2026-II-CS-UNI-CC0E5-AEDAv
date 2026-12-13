cmake_minimum_required(VERSION 3.20)
project(GraphVTK LANGUAGES C CXX)

find_package(VTK 9 REQUIRED COMPONENTS
    CommonCore CommonDataModel FiltersGeneral FiltersSources InteractionStyle
    RenderingCore RenderingFreeType RenderingOpenGL2
)

add_executable(GraphVTK visualizacion/main.cpp)
target_compile_features(GraphVTK PRIVATE cxx_std_23)
target_link_libraries(GraphVTK PRIVATE ${VTK_LIBRARIES})
vtk_module_autoinit(TARGETS GraphVTK MODULES ${VTK_LIBRARIES})

add_executable(TreeVTK visualizacion/tree_main.cpp visualizacion/TreeView.cpp)
target_compile_features(TreeVTK PRIVATE cxx_std_23)
target_link_libraries(TreeVTK PRIVATE ${VTK_LIBRARIES})
vtk_module_autoinit(TARGETS TreeVTK MODULES ${VTK_LIBRARIES})

add_executable(RectangleTreeVTK
    visualizacion/rectangle_tree_main.cpp visualizacion/RectangleTreeView.cpp
)
target_compile_features(RectangleTreeVTK PRIVATE cxx_std_23)
target_link_libraries(RectangleTreeVTK PRIVATE ${VTK_LIBRARIES})
vtk_module_autoinit(TARGETS RectangleTreeVTK MODULES ${VTK_LIBRARIES})
