find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)

qt_standard_project_setup(REQUIRES 6.5)
qt_policy(SET QTP0004 NEW)

qt_add_executable(Caronte WIN32
    main.cpp
    bridge/AppController.hpp
    bridge/AppController.cpp
)

qt_add_qml_module(Caronte
    URI Caronte.UI
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/theme/Theme.qml
        qml/pages/OnboardingPage.qml
        qml/pages/AccountsPage.qml
        qml/pages/SettingsPage.qml
        qml/components/AccountDialog.qml
        qml/components/ConfirmDialog.qml
)

target_include_directories(Caronte
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(Caronte
    PRIVATE
        Caronte::Core
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
)

if(MSVC)
    target_compile_options(Caronte PRIVATE /W4)
else()
    target_compile_options(Caronte PRIVATE -Wall -Wextra -Wpedantic)
endif()
