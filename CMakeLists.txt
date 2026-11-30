cmake_minimum_required(VERSION 3.24)

project(Caronte
    VERSION 0.1.0
    DESCRIPTION "Aplicacion Local-First para gestion de cuentas personales"
    LANGUAGES CXX
)

# Estandar C++20 obligatorio en todo el proyecto (RNF-08)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Exportar compile_commands.json para autocompletado y analisis en IDEs
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(CARONTE_BUILD_TESTS "Compilar tests unitarios de caronte_core con Catch2" ON)
option(CARONTE_BUILD_UI    "Compilar aplicacion grafica de escritorio Qt 6 / QML" ON)

add_subdirectory(core)

if(CARONTE_BUILD_UI)
    add_subdirectory(ui)
endif()

if(CARONTE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
