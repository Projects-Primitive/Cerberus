cmake_minimum_required(VERSION 3.19)
project(watchdog LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network Sql)

qt_standard_project_setup()

qt_add_executable(watchdog
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    scanner.h scanner.cpp
    device.h device.cpp
    watchdog.h watchdog.cpp
    databasemanager.h databasemanager.cpp
    devicesview.h devicesview.cpp
    alert.h alert.cpp
    alertsview.h alertsview.cpp
    ../../dashboard/dashboardview.h
    ../../dashboard/dashboardview.cpp
    ../../trapdoor/trapdoorview.h
    ../../trapdoor/trapdoorview.cpp
    ../../trapdoor/trapdoorview.ui
    ../../gatekeeper/gatekeeperpage.h
    ../../gatekeeper/gatekeeperpage.cpp
    ../../gatekeeper/bannedpage.h
    ../../gatekeeper/bannedpage.cpp
    ../../gatekeeper/reportspage.h
    ../../gatekeeper/reportspage.cpp
    ../../gatekeeper/settingspage.h
    ../../gatekeeper/settingspage.cpp
    ../../gatekeeper/pagehelpers.h
    ../../login/logindialog.h
    ../../login/logindialog.cpp
    ../../login/changecredentialsdialog.h
    ../../login/changecredentialsdialog.cpp
)

target_link_libraries(watchdog
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Sql
        Qt::Network
)

include(GNUInstallDirs)
install(TARGETS watchdog
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET watchdog
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})