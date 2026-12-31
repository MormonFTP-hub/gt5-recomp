# The game code rewritten for speed before it is compiled (GT5_PPU_FAST, on; scripts/ppu_opt.py says what it does).
# Used by the Windows, Linux and Android builds, right after they list the lifted files:
#
#   gt5_ppu_fast(<list of the lifted files> <GT5 folder> <natives list, or "">)
#
# replaces the list with the rewritten files (<build folder>/ppu_fast) and sets GT5_PPU_FAST_ON. The files are made by
# the build itself, all in one step, again only when the game was lifted again or the step changed; a file whose text
# stays the same keeps its object. The hooks of src/native/ppu_natives.txt are put in by the same step.
# -DGT5_PPU_FAST=OFF: the lifted text is compiled as it is, as before v0.1.273.
#
# The step is there twice, with the same result byte for byte: scripts/ppu_opt.py, the reference, takes minutes, and
# scripts/ppu_opt.cpp, built here first, a few seconds. The program is used only while the Python files are those it
# names in its head, and when it ends with anything but 0 the script does the work (the second half of this file, which
# the build runs with cmake -P). -DGT5_PPU_OPT_TOOL=OFF: always the script.
if(CMAKE_SCRIPT_MODE_FILE)
    # cmake -DTOOL=<program> -DPY=<python> -DSCRIPT=<ppu_opt.py> -DGEN=<in> -DOUT=<out> -DNAT=<list or ""> -DHOT=<list> -P ppu_fast.cmake
    set(_nat "")
    if(NAT)
        set(_nat --natives "${NAT}")
    endif()
    execute_process(COMMAND "${TOOL}" "${GEN}" "${OUT}" ${_nat} --hot "${HOT}" RESULT_VARIABLE _rc)
    if(NOT _rc STREQUAL "0")
        message("[ppu-opt] The quick way ended with ${_rc}: scripts/ppu_opt.py does it instead, which takes some minutes.")
        execute_process(COMMAND "${PY}" "${SCRIPT}" "${GEN}" "${OUT}" ${_nat} RESULT_VARIABLE _rc)
        if(NOT _rc STREQUAL "0")
            message(FATAL_ERROR "ppu_opt.py: ${_rc}")
        endif()
    endif()
    return()
endif()
option(GT5_PPU_FAST "rewrite the lifted game code so that it runs faster (scripts/ppu_opt.py)" ON)
option(GT5_PPU_OPT_TOOL "do it with scripts/ppu_opt.cpp (seconds) instead of the Python script (minutes)" ON)

# Sets <var> to the target of the program when it can be used: the Python files it equals are the ones that are here.
function(gt5_ppu_opt_tool var gt5dir)
    set(${var} "" PARENT_SCOPE)
    set(_src "${gt5dir}/scripts/ppu_opt.cpp")
    if(NOT GT5_PPU_OPT_TOOL OR CMAKE_CROSSCOMPILING OR NOT EXISTS "${_src}")
        return()                                    # (Android: a program built here would be one for the phone)
    endif()
    set(_n 0)
    file(STRINGS "${_src}" _lines REGEX "^//   same as: ")
    foreach(_l ${_lines})
        if(NOT _l MATCHES "same as: ([a-z_]+\\.py) ([0-9a-f]+)")
            continue()
        endif()
        set(_want "${CMAKE_MATCH_2}")
        set(_f "${gt5dir}/scripts/${CMAKE_MATCH_1}")
        if(NOT EXISTS "${_f}")
            set(_f "${gt5dir}/src/native/${CMAKE_MATCH_1}")
        endif()
        set(_have "")
        if(EXISTS "${_f}")
            file(READ "${_f}" _t)
            string(REPLACE "\r" "" _t "${_t}")
            string(SHA1 _have "${_t}")
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_f}")
        endif()
        if(NOT _have STREQUAL _want)
            message(STATUS "Game code:       ${_f} is newer than scripts/ppu_opt.cpp: the slow way (scripts/ppu_opt_check.py)")
            return()
        endif()
        math(EXPR _n "${_n} + 1")
    endforeach()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_src}")
    if(NOT _n EQUAL 3)
        return()
    endif()
    if(WIN32 AND DEFINED ENV{LIB})
        # Linked with the C++ library inside: a PC without Microsoft's redistributable has to run it, before the game
        # with its own copy is there. A compiler that came without that library: the script.
        set(_lib OFF)
        foreach(_d $ENV{LIB})
            if(EXISTS "${_d}/libcpmt.lib")
                set(_lib ON)
            endif()
        endforeach()
        if(NOT _lib)
            message(STATUS "Game code:       no libcpmt.lib here: rewritten the slow way")
            return()
        endif()
    endif()
    add_executable(ppu_opt EXCLUDE_FROM_ALL "${_src}")
    set_target_properties(ppu_opt PROPERTIES MSVC_RUNTIME_LIBRARY "MultiThreaded" CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON
                          RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/ppu_opt")
    if(NOT WIN32)
        target_link_libraries(ppu_opt PRIVATE pthread)
    endif()
    set(${var} ppu_opt PARENT_SCOPE)
endfunction()

function(gt5_ppu_fast listvar gt5dir natives)
    set(GT5_PPU_FAST_ON OFF PARENT_SCOPE)
    if(NOT GT5_PPU_FAST)
        message(STATUS "Game code:       as lifted (GT5_PPU_FAST=OFF)")
        return()
    endif()
    # python first: a Windows venv has no python3.exe, and the python3 Windows puts on the PATH only opens the Store
    find_program(GT5_PYTHON NAMES python python3
                 HINTS "${gt5dir}/../venv/Scripts" "${gt5dir}/../venv/bin")
    if(NOT GT5_PYTHON)
        message(STATUS "Game code:       as lifted (no Python found for scripts/ppu_opt.py)")
        return()
    endif()
    set(_dir "${CMAKE_BINARY_DIR}/ppu_fast")
    set(_in "")
    set(_out "")
    set(_gen "")
    foreach(_s ${${listvar}})
        get_filename_component(_n "${_s}" NAME)
        if(_n MATCHES "^ppu_recomp_([0-9]+|table)\\.cpp$")
            list(APPEND _in "${_s}")
            list(APPEND _out "${_dir}/${_n}")
            get_filename_component(_gen "${_s}" DIRECTORY)
        endif()
    endforeach()
    if(NOT _in)
        return()
    endif()
    set(_rest ${${listvar}})
    list(REMOVE_ITEM _rest ${_in})
    set(_nat "")
    set(_natdeps "${gt5dir}/scripts/ppu_hot.txt")
    if(natives AND EXISTS "${natives}")
        set(_nat --natives "${natives}")
        list(APPEND _natdeps "${natives}" "${gt5dir}/scripts/ppu_native_patch.py" "${gt5dir}/src/native/gen_ppu_leaf.py")
    endif()
    foreach(_f "${gt5dir}/input/EBOOT.elf" "${gt5dir}/analysis/version.json")   # the step reads these two as well
        if(EXISTS "${_f}")
            list(APPEND _natdeps "${_f}")
        endif()
    endforeach()
    file(MAKE_DIRECTORY "${_dir}")
    gt5_ppu_opt_tool(_tool "${gt5dir}")
    if(_tool)
        list(LENGTH _nat _n)
        if(_n)
            set(_nat "${natives}")
        endif()
        add_custom_command(OUTPUT ${_out} "${_dir}/ppu_recomp.h"
            COMMAND "${CMAKE_COMMAND}" "-DTOOL=$<TARGET_FILE:${_tool}>" "-DPY=${GT5_PYTHON}" "-DSCRIPT=${gt5dir}/scripts/ppu_opt.py"
                    "-DGEN=${_gen}" "-DOUT=${_dir}" "-DNAT=${_nat}" "-DHOT=${gt5dir}/scripts/ppu_hot.txt"
                    -P "${gt5dir}/cmake/ppu_fast.cmake"
            DEPENDS ${_in} "${_gen}/ppu_recomp.h" ${_tool} "${gt5dir}/scripts/ppu_opt.py" ${_natdeps}
            COMMENT "Preparing the game code" VERBATIM)
    else()
        add_custom_command(OUTPUT ${_out} "${_dir}/ppu_recomp.h"
            COMMAND "${GT5_PYTHON}" "${gt5dir}/scripts/ppu_opt.py" "${_gen}" "${_dir}" ${_nat}
            DEPENDS ${_in} "${_gen}/ppu_recomp.h" "${gt5dir}/scripts/ppu_opt.py" ${_natdeps}
            COMMENT "Preparing the game code (some minutes)" VERBATIM)
    endif()
    # A target of its own: the step then waits for nothing but its input. As part of the game alone it waited for the
    # whole runtime library (over a minute), and every file of the game waits for this step.
    add_custom_target(gt5_game_code DEPENDS ${_out} "${_dir}/ppu_recomp.h")
    # What a build from before v0.1.273 left of the same functions, over 1 GB: nothing uses it any more.
    file(GLOB_RECURSE _old "${CMAKE_BINARY_DIR}/CMakeFiles/gt5.dir/*ppu_recomp_[0-9]*.obj"
         "${CMAKE_BINARY_DIR}/CMakeFiles/gt5.dir/*ppu_recomp_[0-9]*.o" "${CMAKE_BINARY_DIR}/ppu_native/ppu_recomp_[0-9]*.cpp")
    list(FILTER _old EXCLUDE REGEX "/ppu_fast/")
    if(_old)
        list(LENGTH _old _n)
        file(REMOVE ${_old})
        message(STATUS "Old game code:   ${_n} files of an earlier build removed")
    endif()
    set(${listvar} ${_out} ${_rest} PARENT_SCOPE)
    set(GT5_PPU_FAST_ON ON PARENT_SCOPE)
    list(LENGTH _in _n)
    message(STATUS "Game code:       ${_n} files, rewritten for speed (-DGT5_PPU_FAST=OFF: as lifted)")
endfunction()
