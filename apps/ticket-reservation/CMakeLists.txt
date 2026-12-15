cmake_minimum_required(VERSION 3.21)
project(ticket-reservation LANGUAGES CXX)

# Ticket kiosk (touchscreen). Talks to the Go API only (never the database).
# Must build against Qt 6.8 (Debian trixie).

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets Network Quick Qml)
find_package(Qt6 6.8 QUIET COMPONENTS Test)
qt_standard_project_setup(REQUIRES 6.8)

# Logic without widgets or QML: API client, texts, contract defaults, asset
# cache, printed ticket, and the kiosk screen model. Unit tested.
qt_add_library(kiosk_core STATIC
    src/config.h
    src/catalog.h src/catalog.cpp
    src/texts.h src/texts.cpp
    src/asset_store.h src/asset_store.cpp
    src/api_client.h src/api_client.cpp
    src/ticket_printer.h src/ticket_printer.cpp
    src/kiosk_model.h src/kiosk_model.cpp
)
target_link_libraries(kiosk_core PUBLIC Qt6::Gui Qt6::Network)
target_include_directories(kiosk_core PUBLIC src)
# Setting and text defaults come from the agreed contract, embedded at build time.
qt_add_resources(kiosk_core "contracts"
    PREFIX "/contracts"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/../../contracts"
    FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/../../contracts/settings.json"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../contracts/strings.json"
)

# The look shared with the TV (specs/004-look-refresh): BankQueue.Look and the
# bundled IBM Plex fonts.
add_subdirectory(../../qt-look qt-look)

qt_add_executable(ticket-reservation
    src/main.cpp
    src/main_window.h src/main_window.cpp
    src/setup_wizard.h src/setup_wizard.cpp
    src/kiosk_view.h src/kiosk_view.cpp
)
target_link_libraries(ticket-reservation PRIVATE kiosk_core Qt6::Widgets Qt6::Network Qt6::Quick Qt6::Qml)

# The screen's QML, in a static module linked by the app and by tst_qml_pages
# (Q_IMPORT_QML_PLUGIN(BankQueue_KioskPlugin)).
qt_add_library(kiosk_qml STATIC)
qt_add_qml_module(kiosk_qml
    URI BankQueue.Kiosk
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/BankQueue/Kiosk"
    QML_FILES
        qml/Main.qml
        qml/Start_page.qml
        qml/Service_button.qml
        qml/Category_page.qml
        qml/Working_overlay.qml
        qml/Result_page.qml
        qml/Message_page.qml
        qml/Closed_page.qml
        qml/Big_button.qml
        qml/Language_bar.qml
        qml/Header_bar.qml
        qml/Offline_marker.qml
        qml/Idle_page.qml
)
target_link_libraries(kiosk_qml PRIVATE Qt6::Quick)
target_link_libraries(ticket-reservation PRIVATE kiosk_qmlplugin bq_look bq_lookplugin)

install(TARGETS ticket-reservation RUNTIME DESTINATION bin)

if(Qt6Test_FOUND)
    enable_testing()
    foreach(name tst_texts tst_ticket_printer tst_api_client tst_kiosk_model tst_asset_store)
        qt_add_executable(${name} tests/${name}.cpp)
        target_link_libraries(${name} PRIVATE kiosk_core Qt6::Test)
        add_test(NAME ${name} COMMAND ${name})
    endforeach()

    # Loads the screen's QML against a model fed with fixtures.
    qt_add_executable(tst_qml_pages tests/tst_qml_pages.cpp)
    target_link_libraries(tst_qml_pages PRIVATE kiosk_core kiosk_qmlplugin bq_look bq_lookplugin Qt6::Test Qt6::Quick Qt6::Qml)
    add_test(NAME tst_qml_pages COMMAND tst_qml_pages)
endif()
