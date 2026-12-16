cmake_minimum_required(VERSION 3.16)
project(high420 VERSION 0.2.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

include(GNUInstallDirs)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK4 REQUIRED IMPORTED_TARGET gtk4>=4.6)

set(APP_ID io.github.doggydoggywhatnow.High420)

add_executable(420high
  src/main.c
  src/model.c
  src/theme.c
  src/ui_main.c
  src/ui_dialogs.c)
target_link_libraries(420high PRIVATE PkgConfig::GTK4)
target_compile_definitions(420high PRIVATE APP_VERSION="${PROJECT_VERSION}")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(420high PRIVATE -Wall -Wextra)
endif()
if(WIN32)
  # No console window on Windows
  set_target_properties(420high PROPERTIES WIN32_EXECUTABLE ON)
endif()

install(TARGETS 420high RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(UNIX AND NOT APPLE)
  install(FILES data/${APP_ID}.desktop
          DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
  install(FILES data/${APP_ID}.svg
          DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
  install(FILES data/${APP_ID}.metainfo.xml
          DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
endif()
