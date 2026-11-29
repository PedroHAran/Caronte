find_package(SQLite3 REQUIRED)

add_library(caronte_core STATIC
    src/core/uuid.cpp
    src/core/time_utils.cpp
    src/data/database.cpp
    src/data/caronte_repository.cpp
)

add_library(Caronte::Core ALIAS caronte_core)

target_include_directories(caronte_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(caronte_core
    PUBLIC
        SQLite3::SQLite3
)

target_compile_features(caronte_core PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(caronte_core PRIVATE /W4)
else()
    target_compile_options(caronte_core PRIVATE -Wall -Wextra -Wpedantic)
endif()
