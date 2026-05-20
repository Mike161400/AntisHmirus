include(compile_xaml)
include(require_arguments)

# Compile .xaml file in TARGET's sources.
# Automatically extracts .xaml sources from TARGET and includes generated files for compilation,
# making it more convenient than raw compile_xaml().
#
# TARGET - Target to compile .xaml files for.
# Single-value arguments:
# OUTPUT_PATH - Directory to write output files to
# NAMESPACE - XAML namespace
# PCH - Precompiled header
# WINSDK_VERSION - Used SDK version
# MERGED_WINMD_DIR - Directory with merged .winmd file, file must be named <NAMESPACE>.winmd
# XBF_DIR_VAR - Optional, name of variable receiving directory with generated .xbf files
# XBF_FILES_VAR - Optional, name of variable receiving list of generated .xbf files, relative to XBF_DIR_VAR
# Multi-value arguments:
# REF_WINMD - List of reference .winmds (App SDK, Platform SDK .winmds)
function(target_xaml_compile TARGET)
    # Prefix must differ from the function name (CMake parsed-arg variables like target_xaml_compile_OUTPUT_PATH
    # are unreliable when the prefix equals the function name).
    cmake_parse_arguments(TX "" "OUTPUT_PATH;NAMESPACE;PCH;WINSDK_VERSION;MERGED_WINMD_DIR;XBF_DIR_VAR;XBF_FILES_VAR" "REF_WINMD" ${ARGN})
    require_arguments(TX OUTPUT_PATH NAMESPACE PCH WINSDK_VERSION MERGED_WINMD_DIR)

    # Obtain XAML sources from target
    set(xaml_apps "")
    set(xaml_pages "")
    get_target_property(target_src ${TARGET} SOURCES)
    foreach(src IN LISTS target_src)
        get_filename_component(src_ext "${src}" EXT)
        string(TOLOWER "${src_ext}" src_ext)
        if(NOT src_ext STREQUAL ".xaml")
            continue()
        endif()
        get_source_file_property(xaml_type "${src}" VS_XAML_TYPE)
        cmake_path(GET src FILENAME _xaml_fname)
        if(xaml_type STREQUAL "ApplicationDefinition" OR _xaml_fname STREQUAL "App.xaml")
            list(APPEND xaml_apps "${src}")
        else()
            list(APPEND xaml_pages "${src}")
        endif()
    endforeach()

    set(xaml_apps_abs "")
    foreach(p IN LISTS xaml_apps)
        cmake_path(ABSOLUTE_PATH p BASE_DIRECTORY "${CMAKE_SOURCE_DIR}" NORMALIZE OUTPUT_VARIABLE p_abs)
        list(APPEND xaml_apps_abs "${p_abs}")
    endforeach()
    set(xaml_pages_abs "")
    foreach(p IN LISTS xaml_pages)
        cmake_path(ABSOLUTE_PATH p BASE_DIRECTORY "${CMAKE_SOURCE_DIR}" NORMALIZE OUTPUT_VARIABLE p_abs)
        list(APPEND xaml_pages_abs "${p_abs}")
    endforeach()

    # Always use the standalone Windows App SDK XamlCompiler.exe (see compile_xaml.cmake).
    # The Visual Studio MSBuild path depends on Microsoft.Windows.UI.Xaml.Cpp.targets, which
    # ships with optional UWP/XAML tooling and is absent from many "Desktop development with C++" installs.
    set(compile_xaml_args "")
    foreach(arg IN ITEMS XBF_DIR_VAR XBF_FILES_VAR REF_WINMD)
        if(TX_${arg})
            list(APPEND compile_xaml_args ${arg} "${TX_${arg}}")
        endif()
    endforeach()
    compile_xaml(TARGET ${TARGET}_generate_xaml
                OUTPUT_PATH "${TX_OUTPUT_PATH}"
                NAMESPACE "${TX_NAMESPACE}"
                PCH "${TX_PCH}"
                WINSDK_VERSION "${TX_WINSDK_VERSION}"
                MERGED_WINMD_DIR "${TX_MERGED_WINMD_DIR}"
                GENERATED_SOURCES xaml_generated
                XAML_APPS "${xaml_apps_abs}"
                XAML_PAGES "${xaml_pages_abs}"
                ${compile_xaml_args}
                )
    foreach(output_arg IN ITEMS XBF_DIR_VAR XBF_FILES_VAR GENERATED_SOURCES)
        if(TX_${output_arg})
            set(${TX_${output_arg}} "${${TX_${output_arg}}}" PARENT_SCOPE)
        endif()
    endforeach()

    target_sources(${TARGET} PRIVATE ${xaml_generated})

    # XamlTypeInfo.g.cpp includes App.xaml.g.hpp, which otherwise defines wWinMain and VSDesigner
    # exports in every translation unit — duplicate symbols with App.xaml.cpp.
    get_filename_component(_xaml_typeinfo_g_cpp "${TX_OUTPUT_PATH}/XamlTypeInfo.g.cpp" ABSOLUTE)
    set_source_files_properties("${_xaml_typeinfo_g_cpp}" PROPERTIES
        COMPILE_DEFINITIONS "DISABLE_XAML_GENERATED_MAIN;_VSDESIGNER_DONT_LOAD_AS_DLL")
endfunction()