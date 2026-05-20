include_guard()

get_filename_component(WasdkSelfContained_CMakeDir "${CMAKE_CURRENT_LIST_FILE}" DIRECTORY)

# Unpackaged self-contained Windows App SDK deployment (matches WindowsAppSDKSelfContained in MSBuild).
# Requires Microsoft.WindowsAppSDK NuGet (same version as packages.config).
function(wasdk_self_contained_setup target wasdk_root wasdk_cpu)
    if(NOT TARGET "${target}")
        message(FATAL_ERROR "wasdk_self_contained_setup: '${target}' is not a target")
    endif()

    if(wasdk_cpu STREQUAL "x64")
        set(_msix_platform "win10-x64")
    elseif(wasdk_cpu STREQUAL "arm64")
        set(_msix_platform "win10-arm64")
    elseif(wasdk_cpu STREQUAL "x86")
        set(_msix_platform "win10-x86")
    else()
        message(FATAL_ERROR "wasdk_self_contained_setup: unsupported wasdk_cpu='${wasdk_cpu}'")
    endif()

    set(_msix_dir "${wasdk_root}/tools/MSIX/${_msix_platform}")
    set(_staging "${CMAKE_BINARY_DIR}/wasdk_msix_staging/${_msix_platform}")

    set(_foundation_manifest "${wasdk_root}/manifests/Microsoft.WindowsAppSdk.Foundation.manifest")
    set(_winui_manifest "${wasdk_root}/manifests/manifests/Microsoft.WindowsAppSdk.WinUI.manifest")
    set(_ix_manifest "${wasdk_root}/manifests/Microsoft.InteractiveExperiences.manifest")

    foreach(_m IN ITEMS "${_foundation_manifest}" "${_winui_manifest}" "${_ix_manifest}")
        if(NOT EXISTS "${_m}")
            message(FATAL_ERROR "wasdk_self_contained_setup: missing manifest fragment:\n  ${_m}")
        endif()
    endforeach()

    # The shipped Foundation manifest ends with an empty <file name="" /> node that breaks SxS activation.
    file(READ "${_foundation_manifest}" _foundation_manifest_text)
    string(REPLACE "<file name=\"\" />" "" _foundation_manifest_text "${_foundation_manifest_text}")
    set(_foundation_manifest_patched "${CMAKE_BINARY_DIR}/generated/WasdkFoundation.patched.manifest")
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/generated")
    file(WRITE "${_foundation_manifest_patched}" "${_foundation_manifest_text}")

    file(TO_NATIVE_PATH "${_foundation_manifest_patched}" _foundation_manifest_native)
    file(TO_NATIVE_PATH "${_winui_manifest}" _winui_manifest_native)
    file(TO_NATIVE_PATH "${_ix_manifest}" _ix_manifest_native)

    target_compile_definitions(
        "${target}"
        PRIVATE
            MICROSOFT_WINDOWSAPPSDK_SELFCONTAINED=1
            MICROSOFT_WINDOWSAPPSDK_UNDOCKEDREGFREEWINRT_AUTO_INITIALIZE)

    target_sources("${target}" PRIVATE "${wasdk_root}/include/UndockedRegFreeWinRT-AutoInitializer.cpp")

    set_source_files_properties("${wasdk_root}/include/UndockedRegFreeWinRT-AutoInitializer.cpp" PROPERTIES
                                SKIP_PRECOMPILE_HEADERS ON)

    target_link_libraries(
        "${target}"
        PRIVATE
            "${wasdk_root}/lib/win10-${wasdk_cpu}/Microsoft.WindowsAppRuntime.lib")

    target_link_options(
        "${target}"
        PRIVATE
            "/MANIFESTINPUT:${_foundation_manifest_native}"
            "/MANIFESTINPUT:${_winui_manifest_native}"
            "/MANIFESTINPUT:${_ix_manifest_native}")

    add_custom_command(
        TARGET "${target}"
        POST_BUILD
        COMMAND
            "${CMAKE_COMMAND}"
            -DMSIX_DIR="${_msix_dir}"
            -DOUT_DIR="$<TARGET_FILE_DIR:${target}>"
            -DSTAGING="${_staging}"
            -P "${WasdkSelfContained_CMakeDir}/WasdkMsixDeploy.cmake"
        COMMENT "Deploying Windows App SDK self-contained runtime (MSIX payloads) next to $<TARGET_FILE_NAME:${target}>")
endfunction()
