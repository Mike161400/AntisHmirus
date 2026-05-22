cmake_minimum_required(VERSION 3.24)
project(AntiShmirus LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(nuget)
nuget_install()

include(resolve_uap_platform_sdk_version)
resolve_uap_platform_sdk_version(WINSDK_VERSION)

include(generate_winappsdk)
include(generate_XamlMetaDataProvider)
include(make_pri)
include(merge_winmds)
include(run_cppwinrt)
include(target_xaml_compile)
include(target_xaml_sources)
include(winmd_from_idl)
include(wasdk_self_contained)

set(ROOT_NAMESPACE "AntiShmirus")

set(common_args
    WINSDK_VERSION ${WINSDK_VERSION}
    NAMESPACE "${ROOT_NAMESPACE}"
    PCH "pch.h"
)

if(CMAKE_GENERATOR_PLATFORM STREQUAL "ARM64" OR CMAKE_SYSTEM_PROCESSOR MATCHES "ARM64|aarch64")
    set(WASDK_CPU "arm64")
    set(WASDK_RUNTIME "win-arm64")
elseif(CMAKE_GENERATOR_PLATFORM STREQUAL "Win32" OR CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(WASDK_CPU "x86")
    set(WASDK_RUNTIME "win-x86")
else()
    set(WASDK_CPU "x64")
    set(WASDK_RUNTIME "win-x64")
endif()

generate_XamlMetaDataProvider(
    OUTDIR "${CMAKE_CURRENT_BINARY_DIR}/XamlMetaDataProvider"
    IDL_VAR XamlMetaDataProvider_IDL
    CPP_VAR XamlMetaDataProvider_CPP
    ${common_args}
)

generate_winappsdk(
    TARGET AntiShmirus_generate_winappsdk
    OUT "${CMAKE_CURRENT_BINARY_DIR}/generated"
    WINMDS
    WINMD_PATHS
    ${common_args}
)

set(XamlMetaDataProvider_WINMD
    "${CMAKE_CURRENT_BINARY_DIR}/winmd_unmerged/XamlMetaDataProvider.winmd"
)

winmd_from_idl(
    OUT "${CMAKE_CURRENT_BINARY_DIR}/winmd_unmerged/MainWindow.winmd"
    IN "${CMAKE_CURRENT_SOURCE_DIR}/src/MainWindow.idl"
    REF ${WINMD_PATHS}
    ${common_args}
)

winmd_from_idl(
    OUT "${XamlMetaDataProvider_WINMD}"
    IN "${XamlMetaDataProvider_IDL}"
    REF ${WINMD_PATHS}
    ${common_args}
)

merge_winmds(
    TARGET AntiShmirus_merge_winmds
    OUTDIR "${CMAKE_CURRENT_BINARY_DIR}/winmd_merged"
    IN
        "${CMAKE_CURRENT_BINARY_DIR}/winmd_unmerged/MainWindow.winmd"
        "${XamlMetaDataProvider_WINMD}"
    REF ${WINMD_PATHS}
    ${common_args}
)

run_cppwinrt(
    TARGET AntiShmirus_generate_cppwinrt
    IN "${CMAKE_CURRENT_BINARY_DIR}/winmd_merged/${ROOT_NAMESPACE}.winmd"
    OUT "${CMAKE_CURRENT_BINARY_DIR}/generated"
    COMPONENT "${CMAKE_CURRENT_BINARY_DIR}/generated/sources"
    COMPONENT_NAME "${ROOT_NAMESPACE}"
    PREFIX
    OPTIMIZE
    OVERWRITE
    REF ${WINMD_PATHS}
    GENERATED_SOURCES cppwinrt_generated
    ${common_args}
)

#
# RPC MIDL generation
#

set(ANTISHMIRUS_RPC_IDL "${CMAKE_CURRENT_SOURCE_DIR}/src/Rpc/AntiShmirusRpc.idl")
set(ANTISHMIRUS_RPC_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated_rpc")
set(ANTISHMIRUS_RPC_HEADER "${ANTISHMIRUS_RPC_GEN_DIR}/AntiShmirusRpc_h.h")
set(ANTISHMIRUS_RPC_SERVER_STUB "${ANTISHMIRUS_RPC_GEN_DIR}/AntiShmirusRpc_s.c")
set(ANTISHMIRUS_RPC_CLIENT_STUB "${ANTISHMIRUS_RPC_GEN_DIR}/AntiShmirusRpc_c.c")

file(MAKE_DIRECTORY "${ANTISHMIRUS_RPC_GEN_DIR}")

add_custom_command(
    OUTPUT
        "${ANTISHMIRUS_RPC_HEADER}"
        "${ANTISHMIRUS_RPC_SERVER_STUB}"
        "${ANTISHMIRUS_RPC_CLIENT_STUB}"
    COMMAND midl
        /nologo
        /char signed
        /env x64
        /h "${ANTISHMIRUS_RPC_HEADER}"
        /sstub "${ANTISHMIRUS_RPC_SERVER_STUB}"
        /cstub "${ANTISHMIRUS_RPC_CLIENT_STUB}"
        "${ANTISHMIRUS_RPC_IDL}"
    DEPENDS "${ANTISHMIRUS_RPC_IDL}"
    COMMENT "Generating AntiShmirus RPC stubs"
)

add_custom_target(AntiShmirusRpcGenerated
    DEPENDS
        "${ANTISHMIRUS_RPC_HEADER}"
        "${ANTISHMIRUS_RPC_SERVER_STUB}"
        "${ANTISHMIRUS_RPC_CLIENT_STUB}"
)

#
# GUI application
#

add_executable(AntiShmirus WIN32)

add_dependencies(AntiShmirus AntiShmirus_generate_winappsdk)
add_dependencies(AntiShmirus AntiShmirus_merge_winmds)
add_dependencies(AntiShmirus AntiShmirusRpcGenerated)

target_sources(AntiShmirus PRIVATE
    "src/app.manifest"
    "src/app.rc"
    "src/AppEntry.cpp"
    "src/StartupDiagnostics.cpp"
    "src/StartupDiagnostics.h"
    "src/ServiceClient.cpp"
    "src/ServiceClient.h"
    "src/TrayIcon.cpp"
    "src/TrayIcon.h"
    "src/RpcClient.cpp"
    "src/RpcClient.h"
    "${ANTISHMIRUS_RPC_CLIENT_STUB}"
    "${cppwinrt_generated}"
    "${XamlMetaDataProvider_CPP}"
)

target_xaml_sources(AntiShmirus PRIVATE "src/App.xaml" VS_XAML_TYPE ApplicationDefinition)
target_xaml_sources(AntiShmirus PRIVATE "src/MainWindow.xaml")

target_compile_definitions(AntiShmirus PRIVATE UNICODE _UNICODE DISABLE_XAML_GENERATED_MAIN)

set_target_properties(AntiShmirus PROPERTIES
    VS_WINDOWS_TARGET_PLATFORM_MIN_VERSION ${WINSDK_VERSION}
)

get_filename_component(ANTISHMIRUS_PARENT_DIR "${CMAKE_SOURCE_DIR}/.." ABSOLUTE)

target_include_directories(AntiShmirus PRIVATE
    "${ANTISHMIRUS_RPC_GEN_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}/generated"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/${ROOT_NAMESPACE}/src"
    "${ANTISHMIRUS_PARENT_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${Microsoft_Windows_ImplementationLibrary_PATH}/include"
    "${Microsoft_WindowsAppSDK_PATH}/include"
)

target_link_libraries(AntiShmirus PRIVATE
    shell32
    rpcrt4
    advapi32
)

wasdk_self_contained_setup(AntiShmirus "${Microsoft_WindowsAppSDK_PATH}" "${WASDK_CPU}")

target_precompile_headers(AntiShmirus PRIVATE "src/pch.h")
set_source_files_properties(
    "${ANTISHMIRUS_RPC_CLIENT_STUB}"
    PROPERTIES
    SKIP_PRECOMPILE_HEADERS ON
)
target_xaml_compile(AntiShmirus
    OUTPUT_PATH "${CMAKE_CURRENT_BINARY_DIR}/generated"
    MERGED_WINMD_DIR "${CMAKE_CURRENT_BINARY_DIR}/winmd_merged"
    REF_WINMD ${WINMD_PATHS}
    XBF_DIR_VAR xbf_dir
    XBF_FILES_VAR xbf_files
    ${common_args}
)

add_dependencies(AntiShmirus AntiShmirus_generate_xaml_pass2)

set(_wasdk_bootstrap_dll
    "${Microsoft_WindowsAppSDK_PATH}/runtimes/${WASDK_RUNTIME}/native/Microsoft.WindowsAppRuntime.Bootstrap.dll"
)

if(EXISTS "${_wasdk_bootstrap_dll}")
    add_custom_command(
        TARGET AntiShmirus POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${_wasdk_bootstrap_dll}"
            "$<TARGET_FILE_DIR:AntiShmirus>/Microsoft.WindowsAppRuntime.Bootstrap.dll"
    )
endif()

set(ANTISHMIRUS_WINUI_FRAMEWORK_PRI "")

file(GLOB_RECURSE _antishmirus_mux_pri
    LIST_DIRECTORIES FALSE
    CONFIGURE_DEPENDS
    "${Microsoft_WindowsAppSDK_PATH}/**/Microsoft.UI.Xaml.pri"
)

foreach(_cand IN LISTS _antishmirus_mux_pri)
    if(_cand MATCHES "/MrtCore/" OR _cand MATCHES "\\\\MrtCore\\\\")
        set(ANTISHMIRUS_WINUI_FRAMEWORK_PRI "${_cand}")
        break()
    endif()
endforeach()

if(NOT ANTISHMIRUS_WINUI_FRAMEWORK_PRI AND _antishmirus_mux_pri)
    list(GET _antishmirus_mux_pri 0 ANTISHMIRUS_WINUI_FRAMEWORK_PRI)
endif()

if(ANTISHMIRUS_WINUI_FRAMEWORK_PRI)
    add_custom_command(
        TARGET AntiShmirus POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${ANTISHMIRUS_WINUI_FRAMEWORK_PRI}"
            "$<TARGET_FILE_DIR:AntiShmirus>/Microsoft.UI.Xaml.pri"
    )
endif()

set(pri_file "${CMAKE_CURRENT_BINARY_DIR}/resources.pri")

make_pri_postbuild(AntiShmirus
    OUTPUT "${pri_file}"
    DIRECTORY "${xbf_dir}"
    FILES ${xbf_files}
)

add_custom_command(
    TARGET AntiShmirus POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "${pri_file}"
        "$<TARGET_FILE_DIR:AntiShmirus>/AntiShmirus.pri"
)

#
# Windows service
#

add_executable(AntiShmirusService
    "src/Service/ServiceMain.cpp"
    "src/Service/SessionLauncher.cpp"
    "src/Service/SessionLauncher.h"
    "src/Service/RpcServer.cpp"
    "src/Service/RpcServer.h"
    "src/Service/RpcProcedures.c"
    "${ANTISHMIRUS_RPC_SERVER_STUB}"
)
set_source_files_properties(
    "${ANTISHMIRUS_RPC_SERVER_STUB}"
    "src/Service/RpcProcedures.c"
    PROPERTIES
    SKIP_PRECOMPILE_HEADERS ON
)
add_dependencies(AntiShmirusService AntiShmirusRpcGenerated)

target_include_directories(AntiShmirusService PRIVATE
    "${ANTISHMIRUS_RPC_GEN_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Service"
)

target_compile_definitions(AntiShmirusService PRIVATE UNICODE _UNICODE)

target_link_libraries(AntiShmirusService PRIVATE
    advapi32
    wtsapi32
    userenv
    rpcrt4
)

set_target_properties(AntiShmirusService PROPERTIES
    WIN32_EXECUTABLE FALSE
)