# Deploy Windows App SDK self-contained MSIX payloads next to the built executable.
# Invoked as: cmake -P WasdkMsixDeploy.cmake -DMSIX_DIR=... -DOUT_DIR=... -DSTAGING=...
cmake_minimum_required(VERSION 3.24)
if(NOT MSIX_DIR)
    message(FATAL_ERROR "WasdkMsixDeploy: MSIX_DIR not set")
endif()
if(NOT OUT_DIR)
    message(FATAL_ERROR "WasdkMsixDeploy: OUT_DIR not set")
endif()
if(NOT STAGING)
    message(FATAL_ERROR "WasdkMsixDeploy: STAGING not set")
endif()

set(_msix_list
    "${MSIX_DIR}/Microsoft.WindowsAppRuntime.1.6.msix"
    "${MSIX_DIR}/Microsoft.WindowsAppRuntime.DDLM.1.6.msix"
    "${MSIX_DIR}/Microsoft.WindowsAppRuntime.Main.1.6.msix"
    "${MSIX_DIR}/Microsoft.WindowsAppRuntime.Singleton.1.6.msix"
)

foreach(_m IN LISTS _msix_list)
    if(NOT EXISTS "${_m}")
        message(FATAL_ERROR "WasdkMsixDeploy: missing MSIX package:\n  ${_m}")
    endif()
endforeach()

file(MAKE_DIRECTORY "${OUT_DIR}")
file(REMOVE_RECURSE "${STAGING}")
file(MAKE_DIRECTORY "${STAGING}")

foreach(_m IN LISTS _msix_list)
    message(STATUS "WasdkMsixDeploy: extracting (MSIX/ZIP) -> ${STAGING}\n  ${_m}")
    file(ARCHIVE_EXTRACT INPUT "${_m}" DESTINATION "${STAGING}")
endforeach()

message(STATUS "WasdkMsixDeploy: copying extracted runtime to ${OUT_DIR}")
execute_process(
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${STAGING}" "${OUT_DIR}"
    COMMAND_ERROR_IS_FATAL ANY)

if(NOT EXISTS "${OUT_DIR}/Microsoft.WindowsAppRuntime.dll")
    message(FATAL_ERROR
        "WasdkMsixDeploy: expected Microsoft.WindowsAppRuntime.dll after copy.\n"
        "OUT_DIR=${OUT_DIR}\n"
        "Check MSIX extraction (CMake 3.18+ file(ARCHIVE_EXTRACT) requires valid ZIP/MSIX).")
endif()
