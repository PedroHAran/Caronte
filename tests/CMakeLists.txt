include(FetchContent)

FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.7.1
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(Catch2)

add_executable(caronte_core_tests
    test_caronte_core.cpp
)

target_link_libraries(caronte_core_tests
    PRIVATE
        Caronte::Core
        Catch2::Catch2WithMain
)

if(MSVC)
    target_compile_options(caronte_core_tests PRIVATE /W4)
else()
    target_compile_options(caronte_core_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
add_test(NAME caronte_core_tests COMMAND caronte_core_tests)
