# The look shared by the kiosk and the TV (specs/004-look-refresh): the rules of
# contracts/look-rendering.md in Look.js, the gradient, glass and glow items, and
# the bundled default fonts (IBM Plex Sans and Sans Arabic, OFL).
#
# Each app includes it with add_subdirectory(<path>/qt-look qt-look), links
# bq_lookplugin and calls Q_IMPORT_QML_PLUGIN(BankQueue_LookPlugin). It can also
# be built on its own to run tst_look.
cmake_minimum_required(VERSION 3.21)

if(PROJECT_IS_TOP_LEVEL OR NOT DEFINED PROJECT_NAME)
    project(qt-look LANGUAGES CXX)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    find_package(Qt6 6.8 REQUIRED COMPONENTS Gui Quick Qml)
    find_package(Qt6 6.8 QUIET COMPONENTS Test)
    qt_standard_project_setup(REQUIRES 6.8)
else()
    find_package(Qt6 6.8 REQUIRED COMPONENTS Gui Quick Qml)
    find_package(Qt6 6.8 QUIET COMPONENTS Test)
endif()

qt_add_library(bq_look STATIC
    look_fonts.h look_fonts.cpp
)
target_include_directories(bq_look PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(bq_look PUBLIC Qt6::Gui PRIVATE Qt6::Quick)

qt_add_qml_module(bq_look
    URI BankQueue.Look
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/BankQueue/Look"
    QML_FILES
        Look.js
        Gradient_fill.qml
        Glass_card.qml
        Glow.qml
)

set(look_fonts
    IBMPlexSans-Regular.ttf IBMPlexSans-Medium.ttf IBMPlexSans-SemiBold.ttf IBMPlexSans-Bold.ttf
    IBMPlexSansArabic-Regular.ttf IBMPlexSansArabic-Medium.ttf IBMPlexSansArabic-SemiBold.ttf IBMPlexSansArabic-Bold.ttf
    LICENSE.txt
)
list(TRANSFORM look_fonts PREPEND "fonts/")
qt_add_resources(bq_look "look_fonts"
    PREFIX "/"
    FILES ${look_fonts}
)

if(Qt6Test_FOUND AND NOT TARGET tst_look)
    enable_testing()
    qt_add_executable(tst_look tests/tst_look.cpp)
    target_link_libraries(tst_look PRIVATE bq_look bq_lookplugin Qt6::Test Qt6::Qml Qt6::Quick Qt6::Gui)
    target_compile_definitions(tst_look PRIVATE LOOK_JS="${CMAKE_CURRENT_SOURCE_DIR}/Look.js")
    add_test(NAME tst_look COMMAND tst_look)
    set_tests_properties(tst_look PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
