# Invoked at build time: cmake -P <wrapper.cmake>  OR  cmake -P this file after wrapper sets variables
# Variables (set by generated wrapper or environment — see _antishmirus_load_inputs):
#   AntiShmirus_MAKEPRI
#   AntiShmirus_PRICONFIG_XML
#   AntiShmirus_PROJECT_ROOT_FOR_PR
#   AntiShmirus_OUT_PRI
cmake_minimum_required(VERSION 3.24)

macro(_antishmirus_die msg)
  message("")
  message(FATAL_ERROR "${msg}")
endmacro()

# MSBuild/VS sometimes injects escaped quotes into -D values (e.g. \"C:/...\").
# Also accept values from cmake -E env without -D mangling.
function(_antishmirus_normalize_path out_var in_val)
  set(_s "${in_val}")
  
  while(_s MATCHES "^[\"']+")
    string(REGEX REPLACE "^[\"']+" "" _s "${_s}")
  endwhile()
  while(_s MATCHES "[\"']+$")
    string(REGEX REPLACE "[\"']+$" "" _s "${_s}")
  endwhile()
  string(REPLACE "\\\"" "" _s "${_s}")
  string(REPLACE "\"" "" _s "${_s}")
  string(STRIP "${_s}" _s)
  if(NOT _s STREQUAL "")
    cmake_path(NORMAL_PATH _s OUTPUT_VARIABLE _s)
  endif()
  set(${out_var} "${_s}" PARENT_SCOPE)
endfunction()

macro(_antishmirus_load_inputs)
  foreach(_name IN ITEMS AntiShmirus_MAKEPRI AntiShmirus_PRICONFIG_XML AntiShmirus_PROJECT_ROOT_FOR_PR AntiShmirus_OUT_PRI)
    set(_raw "")
    if(DEFINED ${_name})
      set(_raw "${${_name}}")
    endif()
    if(_raw STREQUAL "" AND DEFINED ENV{${_name}})
      set(_raw "$ENV{${_name}}")
    endif()
    _antishmirus_normalize_path(${_name} "${_raw}")
  endforeach()
endmacro()

_antishmirus_load_inputs()

if(AntiShmirus_MAKEPRI STREQUAL "")
  _antishmirus_die("AntiShmirus_run_makepri: AntiShmirus_MAKEPRI is empty.")
endif()
if(NOT EXISTS "${AntiShmirus_MAKEPRI}")
  _antishmirus_die("AntiShmirus_run_makepri: makepri.exe not found at:\n  '${AntiShmirus_MAKEPRI}'")
endif()

if(AntiShmirus_PRICONFIG_XML STREQUAL "" OR NOT EXISTS "${AntiShmirus_PRICONFIG_XML}")
  _antishmirus_die(
    "AntiShmirus_run_makepri: PRI config missing or not found:\n"
    "  '${AntiShmirus_PRICONFIG_XML}'\n"
    "Expected resources.pri.xml next to resources.pri.resfiles from the MakePri prepare step.")
endif()

if(AntiShmirus_PROJECT_ROOT_FOR_PR STREQUAL "")
  _antishmirus_die("AntiShmirus_run_makepri: AntiShmirus_PROJECT_ROOT_FOR_PR is empty.")
endif()
if(NOT IS_DIRECTORY "${AntiShmirus_PROJECT_ROOT_FOR_PR}")
  _antishmirus_die("AntiShmirus_run_makepri: PROJECT_ROOT_FOR_PR is not a directory:\n  '${AntiShmirus_PROJECT_ROOT_FOR_PR}'")
endif()

if(AntiShmirus_OUT_PRI STREQUAL "")
  _antishmirus_die("AntiShmirus_run_makepri: AntiShmirus_OUT_PRI is empty.")
endif()

# Sanity: XBF outputs should exist under the project root used for /pr (typically build/generated).
file(GLOB_RECURSE _xbf_check
  LIST_DIRECTORIES false
  "${AntiShmirus_PROJECT_ROOT_FOR_PR}/*.xbf")
if(NOT _xbf_check)
  _antishmirus_die(
    "AntiShmirus_run_makepri: no .xbf files under:\n  '${AntiShmirus_PROJECT_ROOT_FOR_PR}'\n"
    "Run the XAML compiler pass2 before POST_BUILD, or fix XBF_DIR.")
endif()

get_filename_component(_out_dir "${AntiShmirus_OUT_PRI}" DIRECTORY)
if(NOT EXISTS "${_out_dir}")
  file(MAKE_DIRECTORY "${_out_dir}")
endif()

# Exact argv as passed to CreateProcess (one string per argument).
set(_argv
  "${AntiShmirus_MAKEPRI}"
  "new"
  "/pr" "${AntiShmirus_PROJECT_ROOT_FOR_PR}"
  "/cf" "${AntiShmirus_PRICONFIG_XML}"
  
  "/of" "${AntiShmirus_OUT_PRI}"
  "/o"
)
set(_cmd_line "")
foreach(_a IN LISTS _argv)
  if(_cmd_line STREQUAL "")
    set(_cmd_line "${_a}")
  else()
    set(_cmd_line "${_cmd_line} ${_a}")
  endif()
endforeach()
message(STATUS "AntiShmirus_run_makepri: makepri command line:\n  ${_cmd_line}")

execute_process(
  COMMAND "${AntiShmirus_MAKEPRI}" new
    /pr "${AntiShmirus_PROJECT_ROOT_FOR_PR}"
    /cf "${AntiShmirus_PRICONFIG_XML}"
    
    /of "${AntiShmirus_OUT_PRI}"
    /o
  RESULT_VARIABLE _rc
  OUTPUT_VARIABLE _out
  ERROR_VARIABLE _err
)

string(STRIP "${_out}" _out)
string(STRIP "${_err}" _err)
message(STATUS "AntiShmirus_run_makepri: makepri exit code: ${_rc}")
if(NOT _out STREQUAL "")
  message(STATUS "AntiShmirus_run_makepri: makepri stdout:\n${_out}")
endif()
if(NOT _err STREQUAL "")
  message(STATUS "AntiShmirus_run_makepri: makepri stderr:\n${_err}")
endif()

if(NOT _rc EQUAL 0)
  _antishmirus_die(
    "AntiShmirus_run_makepri: makepri.exe failed (exit code ${_rc}).\n"
    "Command:\n  ${_cmd_line}\n"
    "---- stdout ----\n${_out}\n"
    "---- stderr ----\n${_err}")
endif()

if(NOT EXISTS "${AntiShmirus_OUT_PRI}")
  _antishmirus_die("AntiShmirus_run_makepri: output PRI missing after success exit code:\n  ${AntiShmirus_OUT_PRI}")
endif()

file(SIZE "${AntiShmirus_OUT_PRI}" _sz)
if(_sz EQUAL 0)
  _antishmirus_die("AntiShmirus_run_makepri: output PRI is 0 bytes:\n  ${AntiShmirus_OUT_PRI}")
endif()

message(STATUS "AntiShmirus_run_makepri: OK (${_sz} bytes) -> ${AntiShmirus_OUT_PRI}")
