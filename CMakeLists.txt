cmake_minimum_required(VERSION 3.25)
project("Maxicajero Server Local" VERSION 3.0.2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(ESP_PLATFORM OR CMAKE_SYSTEM_NAME STREQUAL "EspIdf")
    set(IS_ESP_IDF TRUE)
else()
    set(IS_ESP_IDF FALSE)
endif()

if(NOT IS_ESP_IDF)
    find_program(MOLD_FOUND mold)
    if(MOLD_FOUND)
        set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} -fuse-ld=mold")
        set(CMAKE_SHARED_LINKER_FLAGS_RELEASE "${CMAKE_SHARED_LINKER_FLAGS_RELEASE} -fuse-ld=mold")
        message(STATUS "Usando enlazador rápido: mold (${MOLD_FOUND})")
    endif()
    set(CMAKE_C_FLAGS_RELEASE "-O3 -pipe -fPIC -march=native -flto=4 -fno-ipa-icf")
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -pipe -fPIC -march=native -flto=4 -fno-ipa-icf -fno-semantic-interposition")
    set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} -flto=4 -fno-ipa-icf")
    set(CMAKE_SHARED_LINKER_FLAGS_RELEASE "${CMAKE_SHARED_LINKER_FLAGS_RELEASE} -flto=4 -fno-ipa-icf")
endif()

string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" ARCH_NAME)
set(EXECUTABLE_NAME "Maxicajero-Server-${ARCH_NAME}")

find_package(Git QUIET)
if(GIT_FOUND)
    execute_process(
        COMMAND ${GIT_EXECUTABLE} rev-list --count HEAD
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        OUTPUT_VARIABLE PROJECT_VERSION_BUILD
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
endif()

if(NOT PROJECT_VERSION_BUILD)
    set(PROJECT_VERSION_BUILD 0)
endif()

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/include/version.hpp.in
    ${CMAKE_CURRENT_BINARY_DIR}/include/config/version.hpp
    @ONLY
)

find_program(CCACHE_FOUND ccache)
if(CCACHE_FOUND)
    set(CMAKE_C_COMPILER_LAUNCHER "${CCACHE_FOUND}")
    set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_FOUND}")
    message(STATUS "Usando ccache para acelerar compilaciones")
endif()

message(STATUS "${PROJECT_NAME} v${PROJECT_VERSION} (Build ${PROJECT_VERSION_BUILD}) [${ARCH_NAME}]")

option(ENABLE_PRETTY_JSON "Activar formato visual para JSON en logs" OFF)
if(ENABLE_PRETTY_JSON)
    add_compile_definitions(MODO_DEBUG_JSON)
endif()

option(BUILD_TESTS "Compilar pruebas unitarias" ON)

include(FetchContent)

# ================= DEPENDENCIAS DESKTOP (LINUX + LVGL/SDL2) =================
if(NOT IS_ESP_IDF)
    find_package(Crow REQUIRED)
    find_package(PkgConfig REQUIRED)
    find_package(OpenSSL REQUIRED)
    find_package(cpr REQUIRED)
    pkg_check_modules(UDEV REQUIRED IMPORTED_TARGET libudev)
    pkg_check_modules(CJSON REQUIRED IMPORTED_TARGET libcjson)
    find_package(SQLite3 REQUIRED)

    if(BUILD_TESTS)
        find_package(GTest REQUIRED)
    endif()

    # LVGL 9.6: lee lv_conf.h en configure y resuelve/enlaza SDL2 automáticamente
    set(LV_BUILD_CONF_PATH "${CMAKE_CURRENT_SOURCE_DIR}/include/ui/lv_conf.h" CACHE PATH "" FORCE)
    set(LV_BUILD_SET_CONFIG_OPTS ON CACHE BOOL "" FORCE)
    set(LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
        lvgl
        GIT_REPOSITORY https://github.com/lvgl/lvgl.git
        GIT_TAG v9.6.0
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(lvgl)
endif()

# ================= RUST INTEGRATION (CORROSION) =================
FetchContent_Declare(
    Corrosion
    GIT_REPOSITORY https://github.com/corrosion-rs/corrosion.git
    GIT_TAG v0.6
)
FetchContent_MakeAvailable(Corrosion)

# Importamos el crate ubicado en lib/essp_driver
corrosion_import_crate(MANIFEST_PATH lib/essp_driver/Cargo.toml)

# ================= FUENTES LATIN-1 PARA LVGL =================
# Ajusta la carpeta si tus font_adw_*.c están en otro directorio (ej. src/ui/fonts/)
file(GLOB UI_FONT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/*.c"
)

set(SOURCES
    src/main.cpp
    ${UI_FONT_SOURCES}
    #===================MODEL===================
    src/model/log.cpp
    src/model/level_cash.cpp
    src/model/log_historial.cpp
    src/model/pago_pendiente.cpp
    src/model/pago_terminal.cpp
    src/model/roles.cpp
    src/model/usuario_historial.cpp
    src/model/usuarios_roles.cpp
    src/model/usuarios.cpp
    src/model/configuracion.cpp
    src/model/terminales.cpp
    src/model/detalle_movimiento.cpp
    #===================VIEW====================
    src/view/base.venta_pago.cpp
    src/view/base.nip.cpp
    src/view/main_window.cpp
    src/view/refill.cpp
    src/view/config.cpp
    src/view/carrousel.cpp
    src/view/cortinilla_carga.cpp
    src/view/metodo_pago.cpp

    src/view/config/base.validador.cpp
    src/view/config/validador.cpp
    src/view/config/empresa.cpp
    src/view/config/general.cpp
    src/view/config/impresora.cpp
    src/view/config/info.cpp
    src/view/config/roles.cpp
    src/view/config/wifi.cpp
    src/view/config/qr_cloud.cpp
    #================CONTROLLER=================
    src/controller/session.cpp
    src/controller/main_window.cpp
    src/controller/pago.cpp
    #src/controller/pago_manual.cpp
    src/controller/refill.cpp
    src/controller/config.cpp
    src/controller/configuracion.cpp
    src/controller/nip.cpp
    src/controller/nuevo_nip.cpp
    src/controller/log.cpp
    src/controller/config/terminal.cpp
    # src/controller/config/print_operation.cpp  # <- GTK PrintOperation; reemplazar por driver ESC/POS
    src/controller/config/validador.cpp
    src/controller/config/empresa.cpp
    src/controller/config/general.cpp
    src/controller/config/impresora.cpp
    src/controller/config/info.cpp
    src/controller/config/roles.cpp
    src/controller/config/wifi.cpp
    src/controller/config/qr_cloud.cpp

    src/controller/venta/efectivo.cpp
    src/controller/venta/tarjeta.cpp
    src/controller/venta/metodo_pago.cpp
    src/controller/venta/dialmonto.cpp
    #================GLOBAL=================
    src/shared/global.cpp
    #================STATE MACHINE=================
    src/core/context/validador.cpp
    src/core/hub_cash.cpp
    #================CLOUD=================
    src/controller/cloud/cloud.cpp
    src/controller/cloud/worker.cpp
)

add_subdirectory(lib/Sqlit3-cpp-lib/)

add_executable(${EXECUTABLE_NAME} ${SOURCES})

if(NOT IS_ESP_IDF)
    set_source_files_properties(${UI_FONT_SOURCES} PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    target_precompile_headers(${EXECUTABLE_NAME} PRIVATE
        <crow.h>
        <lvgl.h>
        <vector>
        <string>
        <memory>
        <unordered_map>
        <functional>
    )
endif()

target_compile_definitions(${EXECUTABLE_NAME} PRIVATE
    LV_LVGL_H_INCLUDE_SIMPLE
)

if(IS_ESP_IDF)
    target_sources(${EXECUTABLE_NAME} PRIVATE
        src/platform/http_server_esp.cpp
    )
    target_link_libraries(${EXECUTABLE_NAME} PRIVATE
        essp_driver
    )
else()
    target_sources(${EXECUTABLE_NAME} PRIVATE
        src/platform/http_server_crow.cpp
    )
    target_link_libraries(${EXECUTABLE_NAME} PRIVATE
        Sqlite-cpp
        essp_driver
        lvgl::lvgl
        PkgConfig::UDEV
        PkgConfig::CJSON
        cpr::cpr
        Crow::Crow
    )
endif()

target_include_directories(${EXECUTABLE_NAME} PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/include/core
    ${CMAKE_CURRENT_SOURCE_DIR}/include/core/context
    ${CMAKE_CURRENT_SOURCE_DIR}/include/core/interfaces
    ${CMAKE_CURRENT_SOURCE_DIR}/include/core/states
    ${CMAKE_CURRENT_SOURCE_DIR}/include/controller
    ${CMAKE_CURRENT_SOURCE_DIR}/include/controller/venta
    ${CMAKE_CURRENT_SOURCE_DIR}/include/controller/cloud
    ${CMAKE_CURRENT_SOURCE_DIR}/include/view
    ${CMAKE_CURRENT_SOURCE_DIR}/include/view/config
    ${CMAKE_CURRENT_SOURCE_DIR}/include/db
    ${CMAKE_CURRENT_SOURCE_DIR}/include/model
    ${CMAKE_CURRENT_SOURCE_DIR}/include/shared
    ${CMAKE_CURRENT_SOURCE_DIR}/include/ui
    ${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/essp_driver/generated
)

if(NOT IS_ESP_IDF AND BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()