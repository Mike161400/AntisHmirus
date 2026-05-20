# Pick an installed UAP platform SDK version (Platform.xml under Platforms/UAP/<ver>/).
include_guard()

include(win10sdk_root)

# resolve_uap_platform_sdk_version(<out_var> [PREFERRED <ver>])
#
# - Scans ${WIN10SDK_ROOT}/Platforms/UAP/* for 10.0.*.* folders containing Platform.xml
# - Uses PREFERRED (default 10.0.26100.0) when that folder has Platform.xml
# - Otherwise picks the highest version string via NATURAL sort (descending)
function(resolve_uap_platform_sdk_version out_var)
    cmake_parse_arguments(_ru "" "PREFERRED" "" ${ARGN})
    set(_preferred "10.0.26100.0")
    if(_ru_PREFERRED)
        set(_preferred "${_ru_PREFERRED}")
    endif()

    if(NOT WIN10SDK_ROOT)
        message(FATAL_ERROR
            "Could not read Windows 10 SDK install location from the registry "
            "(HKLM/.../Windows Kits/Installed Roots/KitsRoot10). Install the Windows SDK.")
    endif()
    cmake_path(CONVERT "${WIN10SDK_ROOT}" TO_CMAKE_PATH_LIST _sdk_root)
    cmake_path(NORMAL_PATH _sdk_root OUTPUT_VARIABLE _sdk_root)

    set(_uap "${_sdk_root}/Platforms/UAP")
    if(NOT EXISTS "${_uap}")
        message(FATAL_ERROR
            "Windows SDK UAP platform folder is missing:\n  ${_uap}\n"
            "Repair or reinstall the Windows 10/11 SDK (UAP workload / platform files).")
    endif()

    file(GLOB _cand LIST_DIRECTORIES TRUE "${_uap}/*")

    set(_with_platform_xml "")
    set(_all_dirnames "")
    foreach(_d IN LISTS _cand)
        if(NOT IS_DIRECTORY "${_d}")
            continue()
        endif()
        cmake_path(GET _d FILENAME _name)
        list(APPEND _all_dirnames "${_name}")
        if(NOT _name MATCHES "^10\\.0\\.[0-9]+\\.[0-9]+$")
            continue()
        endif()
        if(EXISTS "${_d}/Platform.xml")
            list(APPEND _with_platform_xml "${_name}")
        endif()
    endforeach()

    if(EXISTS "${_uap}/${_preferred}/Platform.xml")
        set(${out_var} "${_preferred}" PARENT_SCOPE)
        return()
    endif()

    list(LENGTH _with_platform_xml _n_ok)
    if(_n_ok EQUAL 0)
        list(REMOVE_DUPLICATES _all_dirnames)
        list(SORT _all_dirnames COMPARE NATURAL ORDER ASCENDING)
        string(REPLACE ";" "\n  " _listed "${_all_dirnames}")
        message(FATAL_ERROR
            "No usable UAP platform SDK found under:\n  ${_uap}\n"
            "Each version subfolder must contain Platform.xml.\n"
            "Directories found (for diagnosis):\n  ${_listed}\n"
            "Install or repair the Windows SDK (include UAP / platform metadata).")
    endif()

    list(SORT _with_platform_xml COMPARE NATURAL ORDER DESCENDING)
    list(GET _with_platform_xml 0 _chosen)
    set(${out_var} "${_chosen}" PARENT_SCOPE)
endfunction()
