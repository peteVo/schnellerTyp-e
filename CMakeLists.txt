# SPDX-License-Identifier: MIT
#
# schnellerTyp-e — cross-platform IME / text transformation tool.
#
#   cmake -B build -DCMAKE_BUILD_TYPE=Release
#   cmake --build build --parallel
#
# See BUILD.md for the per-platform prerequisites.

cmake_minimum_required(VERSION 3.21)

project(schnellerTyp-e
    VERSION 0.7.0
    DESCRIPTION "Cross-platform input method editor and text transformation tool"
    LANGUAGES CXX
)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(SCHNELLERTYPE_BUILD_TESTS "Build the engine unit tests" ON)
option(SCHNELLERTYPE_WERROR "Treat compiler warnings as errors" OFF)
option(SCHNELLERTYPE_BUILD_APP "Build the Qt desktop app and legacy hook backend" ON)
option(SCHNELLERTYPE_BUILD_FCITX5 "Build the native Linux Fcitx 5 input method" OFF)
option(SCHNELLERTYPE_BUILD_MACOS_INPUT_METHOD "Build the native macOS input source" OFF)
option(SCHNELLERTYPE_BUILD_INTERACTIVE_TESTS "Build the Windows scratch-window hook probe" OFF)
option(SCHNELLERTYPE_BUILD_LINUX_DESKTOP_PROBES "Build scratch editors for opt-in Linux desktop tests" OFF)

if(MSVC)
    set(SCHNELLERTYPE_WARNINGS /W4 /permissive- /utf-8)
    if(SCHNELLERTYPE_WERROR)
        list(APPEND SCHNELLERTYPE_WARNINGS /WX)
    endif()
else()
    set(SCHNELLERTYPE_WARNINGS -Wall -Wextra -Wpedantic)
    if(SCHNELLERTYPE_WERROR)
        list(APPEND SCHNELLERTYPE_WARNINGS -Werror)
    endif()
endif()

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------

# 6.4 is the floor so that the Qt shipped by Debian 12 and Ubuntu 24.04 works
# unmodified; everything newer is fine.
if(SCHNELLERTYPE_BUILD_APP)
find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Widgets)
qt_standard_project_setup(REQUIRES 6.4)

find_package(UIOHook REQUIRED)

include(CheckCXXSourceCompiles)
set(CMAKE_REQUIRED_INCLUDES ${UIOHOOK_INCLUDE_DIRS})
# The probes below link as well as compile, so the library has to be on the
# line — otherwise a perfectly good 1.3 install fails at link time and the 1.2
# signature gets used against a 1.3 header.
set(CMAKE_REQUIRED_LIBRARIES ${UIOHOOK_LIBRARIES})

# Both results are cached, and a cached "no" would survive the very fix it is
# telling the user to apply — they would rebuild libuiohook, re-run CMake, and
# see the identical error. Clear them so every configure re-runs the probes.
unset(UIOHOOK_LINKS CACHE)
unset(UIOHOOK_DISPATCH_HAS_USERDATA CACHE)

# --- probe 1: can we link against it at all? --------------------------------
#
# This exists because of the most misleading failure in the whole project. Give
# MSVC a libuiohook built for the wrong architecture and it does not error: it
# emits LNK4272 as a *warning*, silently drops the library, and the build dies
# with four unresolved externals naming our own functions. Nothing in that
# message says "wrong architecture", and nothing points at libuiohook.
#
# hook_stop() is the probe because its signature is identical in 1.2 and 1.3, so
# a failure here means the library is unusable rather than merely a different
# version.
check_cxx_source_compiles("
    #include <uiohook.h>
    int main() { return hook_stop(); }
" UIOHOOK_LINKS)

if(NOT UIOHOOK_LINKS)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(_st_bits "64-bit")
        set(_st_other "32-bit")
    else()
        set(_st_bits "32-bit")
        set(_st_other "64-bit")
    endif()

    set(_st_hint "")
    if(MSVC)
        string(CONCAT _st_hint
            "\n"
            "  On Windows this is nearly always an architecture mismatch. This build is\n"
            "  ${_st_bits}; a ${_st_other} libuiohook is rejected with LNK4272 and then\n"
            "  ignored, which surfaces later as unresolved hook_run / hook_stop /\n"
            "  hook_set_dispatch_proc / hook_post_event.\n"
            "\n"
            "  Confirm with:\n"
            "      dumpbin /headers \"${UIOHOOK_LIBRARY}\" | findstr machine\n"
            "\n"
            "  Rebuild libuiohook into a *fresh* build directory — a CMake build tree\n"
            "  cannot change platform in place:\n"
            "      cmake -S <libuiohook> -B <libuiohook>/build-x64 -A x64 \\\n"
            "            -DBUILD_SHARED_LIBS=ON -DCMAKE_INSTALL_PREFIX=<prefix>\n"
            "      cmake --build <libuiohook>/build-x64 --config Release\n"
            "      cmake --install <libuiohook>/build-x64 --config Release\n"
            "\n"
            "  See WINDOWS-BUILD.md.\n")
    endif()

    message(FATAL_ERROR
        "libuiohook was found at:\n"
        "    ${UIOHOOK_LIBRARY}\n"
        "  but a one-line test program cannot link against it.\n"
        "${_st_hint}"
        "  Alternatively point -DUIOHOOK_ROOT=<prefix> at a working build.")
endif()

# --- probe 2: which dispatch signature? -------------------------------------
#
# libuiohook 1.3 gave hook_set_dispatch_proc a user-data pointer. Detect it
# rather than guessing from a version number, because distributions patch both
# ways.
check_cxx_source_compiles("
    #include <uiohook.h>
    static void proc(uiohook_event* const, void*) {}
    int main() { hook_set_dispatch_proc(&proc, nullptr); return 0; }
" UIOHOOK_DISPATCH_HAS_USERDATA)

unset(CMAKE_REQUIRED_INCLUDES)
unset(CMAKE_REQUIRED_LIBRARIES)
endif()

# ---------------------------------------------------------------------------
# Core — no Qt, no OS headers, fully unit-testable
# ---------------------------------------------------------------------------

add_library(schnellertype_core STATIC
    src/core/Unicode.cpp
    src/core/RuleEngineRegistry.cpp
    src/core/auto/AutoRuleEngine.cpp
    src/core/CompositionSession.cpp
    src/core/accent/AccentLexicon.cpp
    src/core/accent/AccentRuleEngine.cpp
    src/core/german/GermanRuleEngine.cpp
    src/core/vietnamese/VnTables.cpp
    src/core/vietnamese/VietnameseRuleEngine.cpp
    src/core/custom/RuleSetEngine.cpp
)
target_include_directories(schnellertype_core PUBLIC src)
set_target_properties(schnellertype_core PROPERTIES POSITION_INDEPENDENT_CODE ON AUTOMOC OFF)
target_compile_options(schnellertype_core PRIVATE ${SCHNELLERTYPE_WARNINGS}
    $<$<CXX_COMPILER_ID:MSVC>:/bigobj>)

# ---------------------------------------------------------------------------
# Hook layer — libuiohook plus one native injector per platform
# ---------------------------------------------------------------------------

if(SCHNELLERTYPE_BUILD_APP)
set(SCHNELLERTYPE_HOOK_SOURCES
    src/hook/HookService.cpp
    src/hook/KeyMapper.cpp
    src/hook/PlatformSupport.cpp
    src/hook/TextInjector.cpp
)

if(WIN32)
    list(APPEND SCHNELLERTYPE_HOOK_SOURCES src/hook/platform/TextInjectorWindows.cpp
         src/hook/platform/WindowsFocus.cpp)
elseif(APPLE)
    list(APPEND SCHNELLERTYPE_HOOK_SOURCES src/hook/platform/TextInjectorMac.cpp)
elseif(UNIX)
    list(APPEND SCHNELLERTYPE_HOOK_SOURCES src/hook/platform/TextInjectorX11.cpp)
endif()

add_library(schnellertype_hook STATIC ${SCHNELLERTYPE_HOOK_SOURCES})
target_link_libraries(schnellertype_hook PUBLIC schnellertype_core UIOHook::UIOHook)
set_target_properties(schnellertype_hook PROPERTIES POSITION_INDEPENDENT_CODE ON AUTOMOC OFF)

if(UIOHOOK_DISPATCH_HAS_USERDATA)
    target_compile_definitions(schnellertype_hook PRIVATE SCHNELLERTYPE_UIOHOOK_DISPATCH_USERDATA)
endif()

# --- platform definitions and native libraries ------------------------------

if(WIN32)
    target_compile_definitions(schnellertype_hook PUBLIC
        SCHNELLERTYPE_PLATFORM_WINDOWS NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    target_link_libraries(schnellertype_hook PUBLIC user32 advapi32)

elseif(APPLE)
    target_compile_definitions(schnellertype_hook PUBLIC SCHNELLERTYPE_PLATFORM_MACOS)
    find_library(CARBON_LIBRARY Carbon REQUIRED)
    find_library(APPLICATION_SERVICES_LIBRARY ApplicationServices REQUIRED)
    find_library(CORE_GRAPHICS_LIBRARY CoreGraphics REQUIRED)
    find_library(CORE_FOUNDATION_LIBRARY CoreFoundation REQUIRED)
    target_link_libraries(schnellertype_hook PUBLIC
        ${CARBON_LIBRARY}
        ${APPLICATION_SERVICES_LIBRARY}
        ${CORE_GRAPHICS_LIBRARY}
        ${CORE_FOUNDATION_LIBRARY}
    )

elseif(UNIX)
    target_compile_definitions(schnellertype_hook PUBLIC SCHNELLERTYPE_PLATFORM_LINUX)
    find_package(X11 REQUIRED)
    if(NOT X11_XTest_FOUND)
        message(FATAL_ERROR
            "The XTest extension development files are missing. "
            "Install libxtst-dev (Debian/Ubuntu), libXtst-devel (Fedora) or "
            "libxtst (Arch/CachyOS).")
    endif()
    target_link_libraries(schnellertype_hook PUBLIC
        X11::X11
        X11::Xtst
        ${CMAKE_THREAD_LIBS_INIT}
    )
endif()

find_package(Threads REQUIRED)
target_link_libraries(schnellertype_hook PUBLIC Threads::Threads)

# ---------------------------------------------------------------------------
# QML component module
# ---------------------------------------------------------------------------

add_subdirectory(qml/components)

# ---------------------------------------------------------------------------
# Application
# ---------------------------------------------------------------------------

qt_add_executable(schnellerTyp-e
    src/main.cpp
    src/app/AppController.cpp
    src/app/TypingPreview.cpp
    src/app/Diagnostics.cpp
    src/app/RuleSetLoader.cpp
    src/app/Settings.cpp
    src/app/TrayController.cpp
)

foreach(page Main TypingPage LanguagesPage PreferencesPage PersonalWords ApplicationsPage DiagnosticsPage AboutPage)
    set_source_files_properties(qml/${page}.qml PROPERTIES QT_RESOURCE_ALIAS ${page}.qml)
endforeach()

qt_add_qml_module(schnellerTyp-e
    URI SchnellerTypE
    VERSION 1.0
    # Pinned explicitly: Qt 6.5 changed the default from "/" to "/qt/qml", and
    # main.cpp loads the window by URL so the prefix must not move underneath it.
    RESOURCE_PREFIX "/qt/qml"
    QML_FILES qml/Main.qml qml/TypingPage.qml qml/LanguagesPage.qml qml/PreferencesPage.qml
              qml/PersonalWords.qml qml/ApplicationsPage.qml qml/DiagnosticsPage.qml qml/AboutPage.qml
)

find_package(Git QUIET)
set(_source_revision "unknown")
set(_source_commit "unknown")
if(Git_FOUND)
    execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse --show-prefix
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        RESULT_VARIABLE _git_root_found OUTPUT_VARIABLE _git_prefix
        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(_git_root_found EQUAL 0 AND _git_prefix STREQUAL "")
        execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse HEAD
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            OUTPUT_VARIABLE _git_revision OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        if(_git_revision MATCHES "^[0-9a-f]+$")
            set(_source_commit "${_git_revision}")
            string(SUBSTRING "${_source_commit}" 0 12 _source_revision)
            execute_process(COMMAND "${GIT_EXECUTABLE}" diff --quiet HEAD --
                WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" RESULT_VARIABLE _git_dirty)
            if(NOT _git_dirty EQUAL 0)
                string(APPEND _source_revision "-working-tree")
            endif()
        endif()
    endif()
endif()
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/desktop-build-$<CONFIG>.json" CONTENT "{
  \"version\": \"${PROJECT_VERSION}\",
  \"commit\": \"${_source_commit}\",
  \"source\": \"${_source_revision}\",
  \"configuration\": \"$<CONFIG>\",
  \"compiler\": \"${CMAKE_CXX_COMPILER_ID}\",
  \"compilerVersion\": \"${CMAKE_CXX_COMPILER_VERSION}\",
  \"qt\": \"${Qt6_VERSION}\",
  \"testBuild\": $<IF:$<BOOL:${SCHNELLERTYPE_BUILD_TESTS}>,true,false>
}
")
target_compile_definitions(schnellerTyp-e PRIVATE
    SCHNELLERTYPE_VERSION="${PROJECT_VERSION}"
    SCHNELLERTYPE_SOURCE_REVISION="${_source_revision}"
)

target_link_libraries(schnellerTyp-e PRIVATE
    schnellertype_hook
    # Both halves of the QML module: the backing library and the generated
    # plugin that performs the type registration.
    schnellertype_components
    schnellertype_componentsplugin
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Widgets
)

if(WIN32)
    # dbghelp turns the return addresses captured by the crash handler in
    # Diagnostics.cpp into named frames, using the .pdb the build already
    # produces. It ships with Windows, so there is nothing to install.
    target_link_libraries(schnellerTyp-e PRIVATE dbghelp)
endif()

if(MSVC)
    # Emit a .pdb in every configuration, not just Debug. A crash handler is
    # only as useful as the symbols sitting next to the binary, and /DEBUG does
    # not affect the generated code — /OPT:REF,ICF put back the two things it
    # would otherwise disable.
    target_compile_options(schnellerTyp-e PRIVATE $<$<NOT:$<CONFIG:Debug>>:/Zi>)
    target_link_options(schnellerTyp-e PRIVATE
        $<$<NOT:$<CONFIG:Debug>>:/DEBUG>
        $<$<NOT:$<CONFIG:Debug>>:/OPT:REF>
        $<$<NOT:$<CONFIG:Debug>>:/OPT:ICF>
    )
    # MSVC emits C4702 from the Qt 6.8.3 headers while optimizing QML code.
    # Keep the workaround scoped to the desktop target and affected kit.
    if(Qt6_VERSION VERSION_EQUAL "6.8.3")
        target_compile_options(schnellerTyp-e PRIVATE $<$<CONFIG:Release>:/wd4702>)
    elseif(Qt6_VERSION VERSION_EQUAL "6.11.2" AND MSVC_VERSION EQUAL 1952)
        # Qt's generated QVariant conversions instantiate unreachable code
        # in qmetatype.h:502 and qvariant.h:723,728 on this Release kit.
        foreach(page IN ITEMS PersonalWords DiagnosticsPage)
            set_property(SOURCE "${CMAKE_CURRENT_BINARY_DIR}/.rcc/qmlcache/schnellerTyp-e_qml_${page}_qml.cpp"
                APPEND PROPERTY COMPILE_OPTIONS "$<$<CONFIG:Release>:/wd4702>")
        endforeach()
    endif()
endif()

# --- warnings ---------------------------------------------------------------

if(MSVC)
    # /utf-8 is not optional here. The sources are UTF-8 and contain character
    # literals like U'\u00e4' and UTF-8 tables of Vietnamese nuclei. Without it
    # MSVC reads them in the system ANSI code page: the character literals
    # become multi-character constants (a hard error) and the tables become
    # silently wrong bytes, which is worse.
    set(SCHNELLERTYPE_WARNINGS /W4 /permissive- /utf-8)
    if(SCHNELLERTYPE_WERROR)
        list(APPEND SCHNELLERTYPE_WARNINGS /WX)
    endif()
else()
    set(SCHNELLERTYPE_WARNINGS -Wall -Wextra -Wpedantic)
    if(SCHNELLERTYPE_WERROR)
        list(APPEND SCHNELLERTYPE_WARNINGS -Werror)
    endif()
endif()

foreach(target schnellertype_core schnellertype_hook schnellerTyp-e)
    target_compile_options(${target} PRIVATE ${SCHNELLERTYPE_WARNINGS})
endforeach()

# ---------------------------------------------------------------------------
# Platform packaging
# ---------------------------------------------------------------------------

if(WIN32)
    set_target_properties(schnellerTyp-e PROPERTIES WIN32_EXECUTABLE ON)

    # Icon and version resource. Configured rather than used verbatim so the
    # version in Explorer's Properties pane can never drift from project().
    # The icon path is absolute because rc.exe resolves relative paths against
    # its own working directory, not the .rc file's.
    set(SCHNELLERTYPE_ICON_PATH
        "${CMAKE_CURRENT_SOURCE_DIR}/packaging/windows/schnellerTyp-e.ico")
    file(TO_NATIVE_PATH "${SCHNELLERTYPE_ICON_PATH}" SCHNELLERTYPE_ICON_PATH)
    string(REPLACE "\\" "\\\\" SCHNELLERTYPE_ICON_PATH "${SCHNELLERTYPE_ICON_PATH}")
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/packaging/windows/schnellerTyp-e.rc.in"
        "${CMAKE_CURRENT_BINARY_DIR}/schnellerTyp-e.rc"
        @ONLY
    )
    target_sources(schnellerTyp-e PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/schnellerTyp-e.rc")

    # All hook consumers share the runtime directory. Stage the DLL once,
    # even when building just the synthetic tests or the opt-in scratch probe.
    get_filename_component(_uiohook_lib_dir "${UIOHOOK_LIBRARY}" DIRECTORY)
    find_file(UIOHOOK_RUNTIME_DLL
        NAMES uiohook.dll libuiohook.dll
        HINTS "${_uiohook_lib_dir}" "${_uiohook_lib_dir}/../bin"
        NO_DEFAULT_PATH
    )
    if(UIOHOOK_RUNTIME_DLL)
        add_custom_target(schnellertype_hook_runtime
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:schnellerTyp-e>"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${UIOHOOK_RUNTIME_DLL}" "$<TARGET_FILE_DIR:schnellerTyp-e>"
            COMMENT "Staging the Windows hook runtime"
            VERBATIM
        )
        add_dependencies(schnellertype_hook schnellertype_hook_runtime)
    else()
        message(STATUS "uiohook.dll not found next to ${UIOHOOK_LIBRARY} — "
                       "assuming a static libuiohook build.")
    endif()

elseif(APPLE)
    set_target_properties(schnellerTyp-e PROPERTIES
        MACOSX_BUNDLE ON
        MACOSX_BUNDLE_GUI_IDENTIFIER "org.schnellertype.app"
        MACOSX_BUNDLE_BUNDLE_NAME "schnellerTyp-e"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/Info.plist.in"
    )
    # Accessibility is granted per signed bundle: an ad-hoc signature is enough
    # for local use but changes identity on every rebuild, so the permission has
    # to be re-granted. See BUILD.md.
    add_custom_command(TARGET schnellerTyp-e POST_BUILD
        COMMAND codesign --force --deep
                --entitlements "${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/schnellerTyp-e.entitlements"
                --sign - "$<TARGET_BUNDLE_DIR:schnellerTyp-e>"
        COMMENT "Ad-hoc signing the bundle so macOS can grant it Accessibility"
        VERBATIM
    )

elseif(UNIX)
    include(GNUInstallDirs)
    install(TARGETS schnellerTyp-e RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES packaging/linux/schnellerTyp-e.desktop
            DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications)
endif()

endif() # SCHNELLERTYPE_BUILD_APP

# Native input methods share the rule engine and saved preferences. Their host
# owns composition; they have no dependency on libuiohook or Qt Quick.
if(SCHNELLERTYPE_BUILD_APP OR SCHNELLERTYPE_BUILD_FCITX5 OR SCHNELLERTYPE_BUILD_MACOS_INPUT_METHOD)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Core)
    add_library(schnellertype_native STATIC src/app/NativeEngine.cpp src/app/Settings.cpp)
    target_link_libraries(schnellertype_native PUBLIC schnellertype_core Qt6::Core)
    target_compile_options(schnellertype_native PRIVATE ${SCHNELLERTYPE_WARNINGS})
    set_target_properties(schnellertype_native PROPERTIES POSITION_INDEPENDENT_CODE ON AUTOMOC OFF)
endif()

if(SCHNELLERTYPE_BUILD_FCITX5)
    if(NOT UNIX OR APPLE)
        message(FATAL_ERROR "The Fcitx 5 input method requires Linux.")
    endif()
    find_package(Fcitx5Core REQUIRED)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets DBus)
    add_library(schnellertype_setup_checks STATIC src/platform/fcitx5/SetupChecks.cpp src/platform/fcitx5/SetupRepair.cpp)
    target_link_libraries(schnellertype_setup_checks PUBLIC schnellertype_native Qt6::DBus)
    target_compile_options(schnellertype_setup_checks PRIVATE ${SCHNELLERTYPE_WARNINGS})
    target_compile_definitions(schnellertype_setup_checks PRIVATE
        SCHNELLERTYPE_VERSION="${PROJECT_VERSION}"
        SCHNELLERTYPE_SYSTEM_LIBDIR="${FCITX_INSTALL_LIBDIR}")
    set_target_properties(schnellertype_setup_checks PROPERTIES AUTOMOC OFF)
    add_library(schnellertype_fcitx_config STATIC src/platform/fcitx5/Fcitx5Config.cpp)
    target_link_libraries(schnellertype_fcitx_config PUBLIC schnellertype_native Fcitx5::Core)
    target_compile_options(schnellertype_fcitx_config PRIVATE ${SCHNELLERTYPE_WARNINGS})
    set_target_properties(schnellertype_fcitx_config PROPERTIES POSITION_INDEPENDENT_CODE ON AUTOMOC OFF)
    add_library(schnellertype_settings_client STATIC src/platform/fcitx5/SettingsClient.cpp)
    target_include_directories(schnellertype_settings_client PUBLIC src)
    target_link_libraries(schnellertype_settings_client PUBLIC Qt6::DBus)
    target_compile_options(schnellertype_settings_client PRIVATE ${SCHNELLERTYPE_WARNINGS})
    set_target_properties(schnellertype_settings_client PROPERTIES AUTOMOC OFF)
    add_library(schnellertype_setup_ui STATIC src/platform/fcitx5/SetupWindow.cpp src/app/TypingPreview.cpp)
    target_link_libraries(schnellertype_setup_ui PUBLIC schnellertype_setup_checks
        schnellertype_fcitx_config schnellertype_settings_client Qt6::Widgets)
    target_compile_options(schnellertype_setup_ui PRIVATE ${SCHNELLERTYPE_WARNINGS})
    set_target_properties(schnellertype_setup_ui PROPERTIES AUTOMOC OFF)
    add_executable(schnellertype-setup src/platform/fcitx5/setup_main.cpp)
    target_link_libraries(schnellertype-setup PRIVATE schnellertype_setup_ui)
    target_compile_definitions(schnellertype-setup PRIVATE SCHNELLERTYPE_VERSION="${PROJECT_VERSION}")
    target_compile_options(schnellertype-setup PRIVATE ${SCHNELLERTYPE_WARNINGS})
    set_target_properties(schnellertype-setup PROPERTIES AUTOMOC OFF)
    include(GNUInstallDirs)
    add_library(schnellerTyp-e-fcitx5 MODULE src/platform/fcitx5/Fcitx5Engine.cpp)
    target_link_libraries(schnellerTyp-e-fcitx5 PRIVATE schnellertype_fcitx_config)
    target_compile_definitions(schnellerTyp-e-fcitx5 PRIVATE QT_NO_FOREACH)
    target_compile_options(schnellerTyp-e-fcitx5 PRIVATE ${SCHNELLERTYPE_WARNINGS})
    set_target_properties(schnellerTyp-e-fcitx5 PROPERTIES AUTOMOC OFF PREFIX "")
    configure_file(packaging/linux/fcitx5/schnellerTyp-e-fcitx5.conf.in
                   schnellerTyp-e-fcitx5.conf @ONLY)
    install(TARGETS schnellertype-setup RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES packaging/linux/fcitx5/schnellertype-setup.desktop DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications)
    install(TARGETS schnellerTyp-e-fcitx5 LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/fcitx5)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/schnellerTyp-e-fcitx5.conf
            DESTINATION ${CMAKE_INSTALL_DATADIR}/fcitx5/addon)
    install(FILES packaging/linux/fcitx5/schnellerTyp-e.conf
            DESTINATION ${CMAKE_INSTALL_DATADIR}/fcitx5/inputmethod)
    install(FILES src/core/auto/data/LICENSE-CC-BY-SA-4.0.txt
                  src/core/auto/data/NOTICE-wordfreq.md
            DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/schnellerTyp-e/wordfreq)
    install(FILES src/core/auto/data/LICENSE-CC0-1.0.txt
                  src/core/auto/data/NOTICE-german-spelling.md
            DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/schnellerTyp-e/german-spelling)
    install(FILES LICENSE NOTICE.md DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/schnellerTyp-e)
endif()

if(SCHNELLERTYPE_BUILD_MACOS_INPUT_METHOD)
    if(NOT APPLE)
        message(FATAL_ERROR "The InputMethodKit input source requires macOS.")
    endif()
    enable_language(OBJCXX)
    add_executable(schnellerTyp-e-input-method MACOSX_BUNDLE
        src/platform/macos/input_method_main.mm src/platform/macos/InputMethodController.mm)
    target_link_libraries(schnellerTyp-e-input-method PRIVATE schnellertype_native
        "-framework AppKit" "-framework InputMethodKit" "-framework Carbon")
    target_compile_options(schnellerTyp-e-input-method PRIVATE -fobjc-arc)
    set_target_properties(schnellerTyp-e-input-method PROPERTIES
        AUTOMOC OFF OBJCXX_STANDARD 20 OBJCXX_STANDARD_REQUIRED ON
        MACOSX_BUNDLE_BUNDLE_NAME "schnellerTyp-e Input"
        MACOSX_BUNDLE_GUI_IDENTIFIER "org.schnellertype.inputmethod"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/input-method/Info.plist.in")
    add_custom_command(TARGET schnellerTyp-e-input-method POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/src/core/auto/data"
            "$<TARGET_BUNDLE_DIR:schnellerTyp-e-input-method>/Contents/Resources/licenses/wordfreq"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE" "${CMAKE_CURRENT_SOURCE_DIR}/NOTICE.md"
            "$<TARGET_BUNDLE_DIR:schnellerTyp-e-input-method>/Contents/Resources/licenses"
        VERBATIM)
    install(TARGETS schnellerTyp-e-input-method BUNDLE DESTINATION "Library/Input Methods")
endif()

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------

if(SCHNELLERTYPE_BUILD_LINUX_DESKTOP_PROBES)
    if(NOT UNIX OR APPLE)
        message(FATAL_ERROR "Linux desktop probes require Linux.")
    endif()
    find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GTK3 REQUIRED IMPORTED_TARGET gtk+-3.0)
    pkg_check_modules(WAYLAND REQUIRED IMPORTED_TARGET wayland-client xkbcommon)
    find_program(WAYLAND_SCANNER wayland-scanner REQUIRED)
    set(VIRTUAL_KEYBOARD_XML "${CMAKE_CURRENT_SOURCE_DIR}/tests/virtual-keyboard-unstable-v1.xml")
    add_custom_command(OUTPUT virtual-keyboard-client.h virtual-keyboard-protocol.c
        COMMAND ${WAYLAND_SCANNER} client-header "${VIRTUAL_KEYBOARD_XML}" virtual-keyboard-client.h
        COMMAND ${WAYLAND_SCANNER} private-code "${VIRTUAL_KEYBOARD_XML}" virtual-keyboard-protocol.c
        DEPENDS "${VIRTUAL_KEYBOARD_XML}" VERBATIM)
    set(VIRTUAL_POINTER_XML "${CMAKE_CURRENT_SOURCE_DIR}/tests/wlr-virtual-pointer-unstable-v1.xml")
    add_custom_command(OUTPUT virtual-pointer-client.h virtual-pointer-protocol.c
        COMMAND ${WAYLAND_SCANNER} client-header "${VIRTUAL_POINTER_XML}" virtual-pointer-client.h
        COMMAND ${WAYLAND_SCANNER} private-code "${VIRTUAL_POINTER_XML}" virtual-pointer-protocol.c
        DEPENDS "${VIRTUAL_POINTER_XML}" VERBATIM)
    enable_language(C)
    add_executable(schnellertype_wayland_keyboard tests/linux_keyboard.cpp
        "${CMAKE_CURRENT_BINARY_DIR}/virtual-keyboard-protocol.c"
        "${CMAKE_CURRENT_BINARY_DIR}/virtual-keyboard-client.h"
        "${CMAKE_CURRENT_BINARY_DIR}/virtual-pointer-protocol.c"
        "${CMAKE_CURRENT_BINARY_DIR}/virtual-pointer-client.h")
    target_link_libraries(schnellertype_wayland_keyboard PRIVATE Qt6::Core PkgConfig::WAYLAND)
    add_executable(schnellertype_qt_probe tests/linux_qt_probe.cpp)
    target_link_libraries(schnellertype_qt_probe PRIVATE Qt6::Widgets)
    add_executable(schnellertype_gtk_probe tests/linux_gtk_probe.cpp)
    target_link_libraries(schnellertype_gtk_probe PRIVATE Qt6::Core PkgConfig::GTK3)
    foreach(target schnellertype_qt_probe schnellertype_gtk_probe schnellertype_wayland_keyboard)
        set_target_properties(${target} PROPERTIES AUTOMOC OFF)
        target_compile_options(${target} PRIVATE ${SCHNELLERTYPE_WARNINGS})
    endforeach()
endif()

if(SCHNELLERTYPE_BUILD_TESTS)
    enable_testing()
    if(TARGET schnellerTyp-e)
        add_executable(schnellertype_log_tests tests/test_startup_log.cpp src/app/Diagnostics.cpp)
        target_link_libraries(schnellertype_log_tests PRIVATE schnellertype_native)
        if(WIN32)
            target_link_libraries(schnellertype_log_tests PRIVATE dbghelp)
        endif()
        target_compile_definitions(schnellertype_log_tests PRIVATE SCHNELLERTYPE_VERSION="${PROJECT_VERSION}")
        target_compile_options(schnellertype_log_tests PRIVATE ${SCHNELLERTYPE_WARNINGS})
        set_target_properties(schnellertype_log_tests PROPERTIES AUTOMOC OFF)
        add_test(NAME startup-log-privacy COMMAND schnellertype_log_tests)
        target_sources(schnellerTyp-e PRIVATE tests/qt_smoke.cpp)
        target_include_directories(schnellerTyp-e PRIVATE tests)
        target_compile_definitions(schnellerTyp-e PRIVATE SCHNELLERTYPE_ENABLE_SMOKE_TEST)
        set(_smoke_profiles light dark dark-large-text system-colors first-launch capture)
        if(WIN32)
            foreach(scale IN ITEMS 125 150 200)
                list(APPEND _smoke_profiles light-${scale} dark-${scale} system-colors-${scale})
            endforeach()
        endif()
        foreach(appearance IN LISTS _smoke_profiles)
            set(_smoke_options "")
            if(appearance MATCHES "^dark")
                list(APPEND _smoke_options --smoke-dark)
            endif()
            if(appearance MATCHES "large-text$")
                list(APPEND _smoke_options --smoke-large-text)
            endif()
            set(_smoke_scale 1)
            if(appearance MATCHES "125$")
                set(_smoke_scale 1.25)
            elseif(appearance MATCHES "150$")
                set(_smoke_scale 1.5)
            elseif(appearance MATCHES "200$")
                set(_smoke_scale 2)
            endif()
            add_test(NAME desktop-smoke-${appearance} COMMAND schnellerTyp-e
                --no-hook --no-tray --smoke-test "${CMAKE_CURRENT_BINARY_DIR}/smoke-${appearance}" ${_smoke_options})
            set_tests_properties(desktop-smoke-${appearance} PROPERTIES TIMEOUT 25
                ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_SCALE_FACTOR=${_smoke_scale};QT_FORCE_STDERR_LOGGING=1")
            if(appearance MATCHES "^system-colors($|-)")
                set_property(TEST desktop-smoke-${appearance} APPEND PROPERTY
                    ENVIRONMENT "SCHNELLERTYPE_SMOKE_SYSTEM_COLORS=1")
            elseif(appearance STREQUAL "first-launch")
                set_property(TEST desktop-smoke-${appearance} APPEND PROPERTY
                    ENVIRONMENT "SCHNELLERTYPE_SMOKE_FIRST_LAUNCH=1")
            elseif(appearance STREQUAL "capture")
                set_property(TEST desktop-smoke-${appearance} APPEND PROPERTY
                    ENVIRONMENT "SCHNELLERTYPE_SMOKE_CAPTURE=1")
            endif()
            if(WIN32)
                # Offscreen uses FreeType rather than Windows font discovery.
                # Read installed fonts; never bundle/download a test font.
                set_property(TEST desktop-smoke-${appearance} APPEND PROPERTY
                    ENVIRONMENT "QT_QPA_FONTDIR=$ENV{WINDIR}/Fonts")
            endif()
        endforeach()
    endif()
    if(WIN32 AND TARGET schnellertype_hook)
        add_executable(schnellertype_windows_delivery_tests tests/test_windows_delivery.cpp)
        target_link_libraries(schnellertype_windows_delivery_tests PRIVATE schnellertype_hook)
        target_compile_options(schnellertype_windows_delivery_tests PRIVATE ${SCHNELLERTYPE_WARNINGS})
        set_target_properties(schnellertype_windows_delivery_tests PROPERTIES AUTOMOC OFF)
        add_test(NAME windows-delivery-synthetic COMMAND schnellertype_windows_delivery_tests)
    endif()
    add_executable(schnellertype_tests tests/test_core.cpp)
    set_target_properties(schnellertype_tests PROPERTIES AUTOMOC OFF)
    target_link_libraries(schnellertype_tests PRIVATE schnellertype_core)
    target_compile_options(schnellertype_tests PRIVATE ${SCHNELLERTYPE_WARNINGS})
    add_test(NAME engines COMMAND schnellertype_tests)

    add_executable(schnellertype_accent_tests tests/accent_tests.cpp)
    set_target_properties(schnellertype_accent_tests PROPERTIES AUTOMOC OFF)
    target_link_libraries(schnellertype_accent_tests PRIVATE schnellertype_core)
    target_compile_options(schnellertype_accent_tests PRIVATE ${SCHNELLERTYPE_WARNINGS})
    add_test(NAME accent-composition COMMAND schnellertype_accent_tests)
    add_executable(schnellertype_automatic_quality_tests tests/automatic_quality_tests.cpp)
    set_target_properties(schnellertype_automatic_quality_tests PROPERTIES AUTOMOC OFF)
    target_link_libraries(schnellertype_automatic_quality_tests PRIVATE schnellertype_core)
    target_compile_options(schnellertype_automatic_quality_tests PRIVATE ${SCHNELLERTYPE_WARNINGS})
    foreach(language de fr es)
        foreach(corpus development final)
            add_test(NAME auto-${language}-en-${corpus} COMMAND schnellertype_automatic_quality_tests
                     auto-${language}-en "${CMAKE_CURRENT_SOURCE_DIR}/tests/quality/${corpus}-${language}.tsv")
        endforeach()
    endforeach()
    foreach(language fr es)
        add_test(NAME auto-${language}-en-held-out COMMAND schnellertype_automatic_quality_tests
                 auto-${language}-en "${CMAKE_CURRENT_SOURCE_DIR}/tests/quality/held-out-${language}.tsv")
    endforeach()
    add_test(NAME auto-european-quality COMMAND schnellertype_automatic_quality_tests
             auto-european "${CMAKE_CURRENT_SOURCE_DIR}/tests/quality/european.tsv")
    add_test(NAME auto-multilingual-experimental-evaluation COMMAND schnellertype_automatic_quality_tests
             auto-multilingual "${CMAKE_CURRENT_SOURCE_DIR}/tests/quality/all-five.tsv" --report-only)
    add_executable(schnellertype_auto_corpus_tests tests/auto_corpus_tests.cpp)
    set_target_properties(schnellertype_auto_corpus_tests PROPERTIES AUTOMOC OFF)
    target_link_libraries(schnellertype_auto_corpus_tests PRIVATE schnellertype_core)
    target_compile_options(schnellertype_auto_corpus_tests PRIVATE ${SCHNELLERTYPE_WARNINGS})
    add_test(NAME automatic-corpus COMMAND schnellertype_auto_corpus_tests)
    add_executable(schnellertype_vietnamese_regression_tests tests/vietnamese_regression_tests.cpp)
    set_target_properties(schnellertype_vietnamese_regression_tests PROPERTIES AUTOMOC OFF)
    target_link_libraries(schnellertype_vietnamese_regression_tests PRIVATE schnellertype_core)
    target_compile_options(schnellertype_vietnamese_regression_tests PRIVATE ${SCHNELLERTYPE_WARNINGS})
    add_test(NAME vietnamese-regressions COMMAND schnellertype_vietnamese_regression_tests)
    add_executable(schnellertype_vietnamese_priority_tests tests/vietnamese_priority_tests.cpp)
    set_target_properties(schnellertype_vietnamese_priority_tests PROPERTIES AUTOMOC OFF)
    target_link_libraries(schnellertype_vietnamese_priority_tests PRIVATE schnellertype_core)
    target_compile_options(schnellertype_vietnamese_priority_tests PRIVATE ${SCHNELLERTYPE_WARNINGS}
        $<$<CXX_COMPILER_ID:MSVC>:/bigobj>)
    add_test(NAME vietnamese-priority COMMAND schnellertype_vietnamese_priority_tests)
    add_executable(schnellertype_auto_english_audit tests/auto_english_audit.cpp)
    set_target_properties(schnellertype_auto_english_audit PROPERTIES AUTOMOC OFF)
    target_link_libraries(schnellertype_auto_english_audit PRIVATE schnellertype_core)
    target_compile_options(schnellertype_auto_english_audit PRIVATE ${SCHNELLERTYPE_WARNINGS}
        $<$<CXX_COMPILER_ID:MSVC>:/bigobj>)
    add_test(NAME automatic-english-audit COMMAND schnellertype_auto_english_audit)
    if(TARGET schnellertype_native)
        add_executable(schnellertype_native_tests tests/test_native.cpp)
        target_link_libraries(schnellertype_native_tests PRIVATE schnellertype_native)
        target_compile_options(schnellertype_native_tests PRIVATE ${SCHNELLERTYPE_WARNINGS})
        set_target_properties(schnellertype_native_tests PROPERTIES AUTOMOC OFF)
        add_test(NAME native-settings COMMAND schnellertype_native_tests)
        add_executable(schnellertype_repair_tests tests/test_setup_repair.cpp src/platform/fcitx5/SetupRepair.cpp)
        target_include_directories(schnellertype_repair_tests PRIVATE src)
        target_link_libraries(schnellertype_repair_tests PRIVATE Qt6::Core)
        target_compile_options(schnellertype_repair_tests PRIVATE ${SCHNELLERTYPE_WARNINGS})
        set_target_properties(schnellertype_repair_tests PROPERTIES AUTOMOC OFF)
        add_test(NAME setup-repair-rollback COMMAND schnellertype_repair_tests)
    endif()
    if(SCHNELLERTYPE_BUILD_FCITX5)
        add_executable(schnellertype_setup_tests tests/test_setup.cpp)
        target_link_libraries(schnellertype_setup_tests PRIVATE schnellertype_setup_checks)
        target_compile_options(schnellertype_setup_tests PRIVATE ${SCHNELLERTYPE_WARNINGS})
        set_target_properties(schnellertype_setup_tests PROPERTIES AUTOMOC OFF)
        add_test(NAME setup-and-privacy COMMAND schnellertype_setup_tests)
        add_executable(schnellertype_linux_settings_client_tests tests/test_linux_settings_client.cpp)
        target_link_libraries(schnellertype_linux_settings_client_tests PRIVATE schnellertype_settings_client)
        target_compile_options(schnellertype_linux_settings_client_tests PRIVATE ${SCHNELLERTYPE_WARNINGS})
        set_target_properties(schnellertype_linux_settings_client_tests PROPERTIES AUTOMOC OFF)
        add_test(NAME linux-settings-client COMMAND schnellertype_linux_settings_client_tests)
        set_tests_properties(linux-settings-client PROPERTIES TIMEOUT 30)
        set_tests_properties(setup-and-privacy PROPERTIES TIMEOUT 10)
        add_executable(schnellertype_fcitx5_tests tests/test_fcitx5.cpp)
        add_dependencies(schnellertype_fcitx5_tests schnellerTyp-e-fcitx5)
        target_link_libraries(schnellertype_fcitx5_tests PRIVATE schnellertype_native Fcitx5::Core)
        target_compile_options(schnellertype_fcitx5_tests PRIVATE ${SCHNELLERTYPE_WARNINGS})
        set_target_properties(schnellertype_fcitx5_tests PROPERTIES AUTOMOC OFF)
        add_test(NAME fcitx5-composition COMMAND schnellertype_fcitx5_tests
            "${CMAKE_CURRENT_BINARY_DIR}/schnellerTyp-e-fcitx5.conf"
            "${CMAKE_CURRENT_SOURCE_DIR}/packaging/linux/fcitx5/schnellerTyp-e.conf"
            "$<TARGET_FILE_DIR:schnellerTyp-e-fcitx5>")
        set_tests_properties(fcitx5-composition PROPERTIES TIMEOUT 30)
        if(SCHNELLERTYPE_BUILD_LINUX_DESKTOP_PROBES)
            add_executable(schnellertype_settings_probe tests/test_fcitx_settings_widgets.cpp)
            target_link_libraries(schnellertype_settings_probe PRIVATE schnellertype_setup_ui)
            target_compile_options(schnellertype_settings_probe PRIVATE ${SCHNELLERTYPE_WARNINGS})
            set_target_properties(schnellertype_settings_probe PROPERTIES AUTOMOC OFF)
        endif()
    endif()
endif()

if(WIN32 AND SCHNELLERTYPE_BUILD_APP AND SCHNELLERTYPE_BUILD_INTERACTIVE_TESTS)
    add_executable(schnellertype_hook_probe tests/windows_hook_probe.cpp)
    target_link_libraries(schnellertype_hook_probe PRIVATE schnellertype_hook shell32)
    target_compile_options(schnellertype_hook_probe PRIVATE ${SCHNELLERTYPE_WARNINGS})
    set_target_properties(schnellertype_hook_probe PROPERTIES AUTOMOC OFF WIN32_EXECUTABLE ON)
    if(MINGW)
        target_link_options(schnellertype_hook_probe PRIVATE -municode)
    endif()
    # Deliberately not a normal CTest: it creates a scratch window and sends
    # real keystrokes. Run explicitly on an unlocked Windows desktop.
endif()

# ---------------------------------------------------------------------------

message(STATUS "")
message(STATUS "schnellerTyp-e ${PROJECT_VERSION}")
message(STATUS "  Qt              : ${Qt6_VERSION}")
message(STATUS "  libuiohook      : ${UIOHOOK_LIBRARY}")
message(STATUS "  dispatch userdata: ${UIOHOOK_DISPATCH_HAS_USERDATA}")
message(STATUS "  tests           : ${SCHNELLERTYPE_BUILD_TESTS}")
message(STATUS "")
