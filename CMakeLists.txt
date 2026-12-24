cmake_minimum_required(VERSION 3.19)

# Select the scanner before project() initializes compiler dependency support.
# Localized MSVC /showIncludes output can otherwise silently lose header dependencies.
if(CMAKE_GENERATOR MATCHES "Makefiles")
    set(CMAKE_DEPENDS_USE_COMPILER FALSE)
endif()

project(QtHumanMotionRetrieval LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(D3DX_ROOT
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/d3dx/build/native"
)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(QtHumanMotionRetrieval
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    source/BVHActor.cpp source/BVHActor.h source/edgeGV.cpp source/edgeGV.h source/graphwidget.cpp source/graphwidget.h source/MyGraphWidget.cpp source/MyGraphWidget.h source/node.cpp source/node.h source/QBVHPlayer.cpp source/QBVHPlayer.h source/QD3DScene.cpp source/QD3DScene.h source/QSketchPad.cpp source/QSketchPad.h source/QSketchPadTest.cpp source/QSketchPadTest.h source/QSketchSearch.cpp source/QSketchSearch.h source/qtd3drenderer.cpp source/qtd3drenderer.h
)

target_include_directories(QtHumanMotionRetrieval PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/source")

target_include_directories(QtHumanMotionRetrieval SYSTEM PRIVATE
    "${D3DX_ROOT}/include"
)

target_compile_definitions(QtHumanMotionRetrieval PRIVATE
    NOMINMAX WIN32_LEAN_AND_MEAN
)

target_compile_options(QtHumanMotionRetrieval PRIVATE /utf-8)

target_link_libraries(QtHumanMotionRetrieval
    PRIVATE
        Qt::Core
        Qt::Widgets
        d3d9
        "${D3DX_ROOT}/release/lib/x64/d3dx9.lib"
)

install(TARGETS QtHumanMotionRetrieval
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET QtHumanMotionRetrieval
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

add_custom_command(TARGET QtHumanMotionRetrieval POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:QtHumanMotionRetrieval>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/STYLE.txt"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/1754.bvh"
        "$<TARGET_FILE_DIR:QtHumanMotionRetrieval>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/BVH1_style"
        "$<TARGET_FILE_DIR:QtHumanMotionRetrieval>/assets/BVH1_style"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${D3DX_ROOT}/release/bin/x64/D3DX9_43.dll"
        "$<TARGET_FILE_DIR:QtHumanMotionRetrieval>/D3DX9_43.dll"
)

install(DIRECTORY assets/ DESTINATION "${CMAKE_INSTALL_BINDIR}/assets"
    PATTERN "OutBvhData*.txt" EXCLUDE
    PATTERN "SkeletonNodesPosToKeyFrame.txt" EXCLUDE
)
