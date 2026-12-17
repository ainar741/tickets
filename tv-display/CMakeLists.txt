cmake_minimum_required(VERSION 3.21)
project(bq-tv VERSION 0.1.0 LANGUAGES CXX)

# TV display of the branch hall ("Monitor Preview"). Started by bq-screen-manager
# on the HDMI output. See README.md and specs/001-tv-display/.
#
# Must build against Qt 6.8 (Debian trixie): do not use newer Qt APIs.

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Network Gui Quick Qml Multimedia)
find_package(Qt6 6.8 QUIET COMPONENTS Test)
qt_standard_project_setup(REQUIRES 6.8)

# ---------------------------------------------------------------- core logic
# Everything that has rules (protocol, state, queue, schedule, cache) lives here
# and is unit tested without QML, audio or a screen.
qt_add_library(bqtv_core STATIC
    src/log.h src/log.cpp
    src/config.h src/config.cpp
    src/backoff.h src/backoff.cpp
    src/serverclock.h src/serverclock.cpp
    src/connection.h src/connection.cpp
    src/call.h
    src/json_id.h
    src/settingsdefaults.h src/settingsdefaults.cpp
    src/statestore.h src/statestore.cpp
    src/models.h src/models.cpp
    src/voicepack.h src/voicepack.cpp
    src/announcer.h src/announcer.cpp
    src/adcache.h src/adcache.cpp
    src/scheduler.h src/scheduler.cpp
    src/commands.h src/commands.cpp
    src/tvapp.h src/tvapp.cpp
)
target_include_directories(bqtv_core PUBLIC src)
target_compile_definitions(bqtv_core PUBLIC BQTV_VERSION="${PROJECT_VERSION}")
target_link_libraries(bqtv_core PUBLIC Qt6::Core Qt6::Network Qt6::Gui)
# Setting and text defaults come from the agreed contract, embedded at build time.
qt_add_resources(bqtv_core "contracts"
    PREFIX "/contracts"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/../contracts"
    FILES "${CMAKE_CURRENT_SOURCE_DIR}/../contracts/settings.json"
          "${CMAKE_CURRENT_SOURCE_DIR}/../contracts/strings.json"
)
# Small flags for the exchange rates (flag-icons, MIT), as :/flags/<currency>.png.
file(GLOB bqtv_flags CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/flags/*.png")
qt_add_resources(bqtv_core "flags"
    PREFIX "/"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES ${bqtv_flags}
)

# ---------------------------------------------------------------- look
# The look shared with the kiosk (specs/004-look-refresh): BankQueue.Look and the
# bundled IBM Plex fonts.
add_subdirectory(../qt-look qt-look)

# ---------------------------------------------------------------- application
qt_add_executable(bq-tv
    src/main.cpp
    src/soundclipplayer.h src/soundclipplayer.cpp
)
# The screen's QML, in a static module linked by the app and by tst_qml_pages
# (Q_IMPORT_QML_PLUGIN(BankQueue_TvPlugin)).
qt_add_library(bqtv_qml STATIC)
qt_add_qml_module(bqtv_qml
    URI BankQueue.Tv
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/BankQueue/Tv"
    QML_FILES
        qml/Main.qml
        qml/Strings.js
        qml/I18nLabel.qml
        qml/CurrentCall.qml
        qml/CallsPanel.qml
        qml/Waiting_tile.qml
        qml/Waiting_icon.qml
        qml/AdPanel.qml
        qml/Ticker.qml
        qml/Ticker_rate.qml
        qml/Clock.qml
        qml/OfflineDot.qml
)
target_link_libraries(bqtv_qml PRIVATE Qt6::Quick Qt6::Multimedia)
target_link_libraries(bq-tv PRIVATE bqtv_core bqtv_qmlplugin bq_look bq_lookplugin Qt6::Gui Qt6::Quick Qt6::Multimedia)

include(GNUInstallDirs)
install(TARGETS bq-tv RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES tv.conf DESTINATION /etc/bank-queue)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/voice")
    install(DIRECTORY voice/ DESTINATION share/bank-queue/tv/voice)
endif()

# ---------------------------------------------------------------- tests
if(Qt6Test_FOUND)
    enable_testing()
    function(bqtv_add_test name)
        qt_add_executable(${name} tests/${name}.cpp)
        target_link_libraries(${name} PRIVATE bqtv_core Qt6::Test)
        target_compile_definitions(${name} PRIVATE
            BQTV_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
            BQTV_TOOLS="${CMAKE_CURRENT_SOURCE_DIR}/tools"
            BQTV_LOOK_FONTS="${CMAKE_CURRENT_SOURCE_DIR}/../qt-look/fonts")
        add_test(NAME ${name} COMMAND ${name})
        set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endfunction()
    bqtv_add_test(tst_config)
    bqtv_add_test(tst_backoff)
    bqtv_add_test(tst_serverclock)
    bqtv_add_test(tst_statestore)
    bqtv_add_test(tst_voicepack)
    bqtv_add_test(tst_announcer)
    bqtv_add_test(tst_scheduler)
    bqtv_add_test(tst_adcache)
    bqtv_add_test(tst_brand_assets)

    # The screen itself: every layout and palette, offscreen, any QML warning fails.
    qt_add_executable(tst_qml_pages tests/tst_qml_pages.cpp)
    target_link_libraries(tst_qml_pages PRIVATE bqtv_core bqtv_qmlplugin bq_look bq_lookplugin
                          Qt6::Test Qt6::Quick Qt6::Qml Qt6::Multimedia)
    target_compile_definitions(tst_qml_pages PRIVATE BQTV_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
                               BQTV_LOOK_FONTS="${CMAKE_CURRENT_SOURCE_DIR}/../qt-look/fonts")
    add_test(NAME tst_qml_pages COMMAND tst_qml_pages)
    set_tests_properties(tst_qml_pages PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
