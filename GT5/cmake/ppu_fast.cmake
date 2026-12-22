# The game code rewritten for speed before it is compiled (GT5_PPU_FAST, on; scripts/ppu_opt.py says what it does).
# Used by the Windows, Linux and Android builds, right after they list the lifted files:
#
#   gt5_ppu_fast(<list of the lifted files> <GT5 folder> <natives list, or "">)
#
# replaces the list with the rewritten files (<build folder>/ppu_fast) and sets GT5_PPU_FAST_ON. The files are made by
# the build itself, all in one step, again only when the game was lifted again or the step changed; a file whose text
# stays the same keeps its object. The hooks of src/native/ppu_natives.txt are put in by the same step.
# -DGT5_PPU_FAST=OFF: the lifted text is compiled as it is, as before v0.1.273.
option(GT5_PPU_FAST "rewrite the lifted game code so that it runs faster (scripts/ppu_opt.py)" ON)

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
    set(_natdeps "")
    if(natives AND EXISTS "${natives}")
        set(_nat --natives "${natives}")
        set(_natdeps "${natives}" "${gt5dir}/scripts/ppu_native_patch.py" "${gt5dir}/src/native/gen_ppu_leaf.py")
    endif()
    foreach(_f "${gt5dir}/input/EBOOT.elf" "${gt5dir}/analysis/version.json")   # the step reads these two as well
        if(EXISTS "${_f}")
            list(APPEND _natdeps "${_f}")
        endif()
    endforeach()
    file(MAKE_DIRECTORY "${_dir}")
    add_custom_command(OUTPUT ${_out} "${_dir}/ppu_recomp.h"
        COMMAND "${GT5_PYTHON}" "${gt5dir}/scripts/ppu_opt.py" "${_gen}" "${_dir}" ${_nat}
        DEPENDS ${_in} "${_gen}/ppu_recomp.h" "${gt5dir}/scripts/ppu_opt.py" ${_natdeps}
        COMMENT "Preparing the game code (about a minute)" VERBATIM)
    set(${listvar} ${_out} ${_rest} PARENT_SCOPE)
    set(GT5_PPU_FAST_ON ON PARENT_SCOPE)
    list(LENGTH _in _n)
    message(STATUS "Game code:       ${_n} files, rewritten for speed (-DGT5_PPU_FAST=OFF: as lifted)")
endfunction()
