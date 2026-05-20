# Get path to a tool in the Microsoft.Windows.SDK.BuildTools package
include_guard()

include(arch_name)
include(check_nuget_package)
check_nuget_package(Microsoft.Windows.SDK.BuildTools REQUIRED)

# Get path to a tool in the Microsoft.Windows.SDK.BuildTools package
#
# VAR - Variable receiving path to tool
# NAME - Name of tool
# REQUIRED - (optional) Indicates a required tool
function(find_sdk_buildtool VAR NAME)
    # Below ${Microsoft_Windows_SDK_BuildTools_PATH}/bin is a subdir with the version number
    set(bindir "${Microsoft_Windows_SDK_BuildTools_PATH}/bin")
    file(GLOB bindirs LIST_DIRECTORIES TRUE CONFIGURE_DEPENDS "${bindir}/*")
    list(GET bindirs 0 bindir)

    get_host_system_arch_name(arch)
    set(bindir "${bindir}/${arch}")

    set(find_args "")
    list(APPEND find_args "${VAR}")
    list(APPEND find_args "${NAME}")
    list(APPEND find_args PATHS "${bindir}")
    list(APPEND find_args NO_DEFAULT_PATH)
    if(REQUIRED IN_LIST ARGV)
        list(APPEND find_args REQUIRED)
    endif()
    find_program(${find_args})
    set(${VAR} "${${VAR}}" PARENT_SCOPE)
endfunction()

# Find makepri.exe without hardcoding a Windows SDK build number.
# Searches (in order of collection, then picks newest SDK version folder):
#   - Microsoft.Windows.SDK.BuildTools NuGet (Microsoft_Windows_SDK_BuildTools_PATH)
#   - ${CMAKE_BINARY_DIR}/packages/Microsoft.Windows.SDK.BuildTools.*/bin/<ver>/<arch>/makepri.exe
#   - C:/Program Files (x86)/Windows Kits/10/bin/<ver>/<arch>/makepri.exe
#   - C:/Program Files/Windows Kits/10/bin/<ver>/<arch>/makepri.exe
#
# OUT_VAR - name of variable to receive absolute path to makepri.exe (empty if not found)
function(find_sdk_makepri OUT_VAR)
    get_host_system_arch_name(_mp_arch)

    set(_candidates "")

    if(DEFINED Microsoft_Windows_SDK_BuildTools_PATH AND EXISTS "${Microsoft_Windows_SDK_BuildTools_PATH}")
        set(_bt_root "${Microsoft_Windows_SDK_BuildTools_PATH}")
        file(GLOB _bt_glob "${_bt_root}/bin/*/${_mp_arch}/makepri.exe")
        list(APPEND _candidates ${_bt_glob})
    endif()

    if(CMAKE_BINARY_DIR)
        file(GLOB _pkg_glob "${CMAKE_BINARY_DIR}/packages/Microsoft.Windows.SDK.BuildTools.*/bin/*/${_mp_arch}/makepri.exe")
        list(APPEND _candidates ${_pkg_glob})
    endif()

    foreach(_kits_bin IN ITEMS
            "C:/Program Files (x86)/Windows Kits/10/bin"
            "C:/Program Files/Windows Kits/10/bin")
        if(EXISTS "${_kits_bin}")
            file(GLOB _kits_glob "${_kits_bin}/*/${_mp_arch}/makepri.exe")
            list(APPEND _candidates ${_kits_glob})
        endif()
    endforeach()

    set(_uniq "")
    foreach(_p IN LISTS _candidates)
        if(NOT _p STREQUAL "" AND EXISTS "${_p}")
            cmake_path(NORMAL_PATH _p OUTPUT_VARIABLE _pn)
            list(APPEND _uniq "${_pn}")
        endif()
    endforeach()
    if(_uniq)
        list(REMOVE_DUPLICATES _uniq)
    endif()

    if(NOT _uniq)
        set(${OUT_VAR} "" PARENT_SCOPE)
        return()
    endif()

    set(_versions "")
    foreach(_p IN LISTS _uniq)
        get_filename_component(_arch_dir "${_p}" DIRECTORY)
        get_filename_component(_ver_dir "${_arch_dir}" DIRECTORY)
        get_filename_component(_vn "${_ver_dir}" NAME)
        if(_vn MATCHES "^[0-9]+(\\.[0-9]+)*$")
            list(APPEND _versions "${_vn}")
        endif()
    endforeach()

    set(_picked "")
    set(_best_ver "")
    if(_versions)
        list(REMOVE_DUPLICATES _versions)
        list(SORT _versions COMPARE NATURAL ORDER DESCENDING)
        list(GET _versions 0 _best_ver)

        set(_matches "")
        foreach(_p IN LISTS _uniq)
            get_filename_component(_arch_dir "${_p}" DIRECTORY)
            get_filename_component(_ver_dir "${_arch_dir}" DIRECTORY)
            get_filename_component(_vn "${_ver_dir}" NAME)
            if(_vn STREQUAL _best_ver)
                list(APPEND _matches "${_p}")
            endif()
        endforeach()
        if(_matches)
            list(SORT _matches COMPARE NATURAL ORDER DESCENDING)
            list(GET _matches 0 _picked)
        endif()
    endif()

    if(NOT _picked)
        list(SORT _uniq COMPARE NATURAL ORDER DESCENDING)
        list(GET _uniq 0 _picked)
        if(_best_ver STREQUAL "")
            set(_best_ver "n/a")
        endif()
    endif()

    set(${OUT_VAR} "${_picked}" PARENT_SCOPE)
    if(_picked)
        list(LENGTH _uniq _nuniq)
        message(STATUS "AntiShmirus: makepri.exe -> ${_picked} (newest SDK folder ${_best_ver} among ${_nuniq} candidate(s))")
    endif()
endfunction()
