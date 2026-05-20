# Find .winmd files for AppSDK packages
include_guard()

include(check_nuget_package)
check_nuget_package(Microsoft.WindowsAppSDK REQUIRED)

# Get list of uap* directories to search for .winmd files (contract WinMDs live under uap10.0.<build>).
function(_appsdk_uap_paths PATHS WINSDK_VERSION)
    set(out_paths "")
    set(lib_path "${Microsoft_WindowsAppSDK_PATH}/lib")
    file(GLOB candidates LIST_DIRECTORIES TRUE RELATIVE "${lib_path}" CONFIGURE_DEPENDS "${lib_path}/uap*")

    set(contract_subdirs "")
    foreach(subdir IN LISTS candidates)
        if(subdir MATCHES "^uap10\\.0\\.[0-9]+$")
            list(APPEND contract_subdirs "${subdir}")
        elseif(subdir STREQUAL "uap10.0")
            list(APPEND out_paths "${lib_path}/${subdir}")
        endif()
    endforeach()

    set(qualified "")
    foreach(subdir IN LISTS contract_subdirs)
        string(REGEX REPLACE "^uap" "" contract_ver "${subdir}")
        if(NOT contract_ver VERSION_LESS WINSDK_VERSION)
            list(APPEND qualified "${subdir}")
        endif()
    endforeach()

    set(chosen "")
    if(qualified)
        list(SORT qualified COMPARE NATURAL ORDER ASCENDING)
        list(GET qualified 0 chosen)
    elseif(contract_subdirs)
        # No packaged contract meets WINSDK_VERSION (e.g. 10.0.26100 vs newest uap10.0.18362): use highest available.
        list(SORT contract_subdirs COMPARE NATURAL ORDER DESCENDING)
        list(GET contract_subdirs 0 chosen)
    endif()

    if(chosen)
        list(INSERT out_paths 0 "${lib_path}/${chosen}")
    endif()

    set(${PATHS} ${out_paths} PARENT_SCOPE)
endfunction()

# Find a single .winmd in a list of path candidates
function(_find_appsdk_winmd VAR PATHS WINMD_NAME)
    foreach(test_dir IN LISTS PATHS)
        set(test_path "${test_dir}/${WINMD_NAME}")
        if(EXISTS "${test_path}")
            set(${VAR} "${test_path}" PARENT_SCOPE)
            return()
        endif()
    endforeach()
    set(${VAR} "${test_path}" NOTFOUND)
endfunction()

# Find .winmd files for AppSDK packages.
#
# PATHS_VAR - Variable to receive paths with WinMDs
# WINSDK_VERSION - SDK version to locate .winmds in
# PACKAGES - One or more packages to locate .winmds for
function(find_appsdk_winmds)
    cmake_parse_arguments(appsdk_winmd "" "PATHS_VAR;WINSDK_VERSION" "PACKAGES" ${ARGV})
    if(NOT appsdk_winmd_PATHS_VAR)
        message(FATAL_ERROR "PATHS_VAR argument missing")
    endif()
    if(NOT appsdk_winmd_WINSDK_VERSION)
        message(FATAL_ERROR "WINSDK_VERSION argument missing")
    endif()
    set(${appsdk_winmd_PATHS_VAR} "")

    _appsdk_uap_paths(paths ${appsdk_winmd_WINSDK_VERSION})
    foreach(appsdk_winmd IN LISTS appsdk_winmd_PACKAGES)
        _find_appsdk_winmd(winmd_path "${paths}" "${appsdk_winmd}.winmd")
        if(NOT winmd_path)
            message(WARNING "Could not find .winmd for ${appsdk_winmd}")
            continue()
        endif()
        list(APPEND ${appsdk_winmd_PATHS_VAR} "${winmd_path}")
    endforeach()

    set(${appsdk_winmd_PATHS_VAR} ${${appsdk_winmd_PATHS_VAR}} PARENT_SCOPE)
endfunction()
