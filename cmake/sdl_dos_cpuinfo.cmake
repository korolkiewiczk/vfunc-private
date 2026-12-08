# Work around the pinned SDL revision's conditional CPUID asm output.
# Compile a marked copy in the build tree; leave the SDL checkout untouched.
function(game_fix_sdl_dos_cpuinfo)
    set(original "${REMAKE_SDL_SOURCE}/src/cpuinfo/SDL_cpuinfo.c")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${original}")
    file(READ "${original}" cpuinfo)
    set(broken ": \"=m\" (has_CPUID)")
    string(FIND "${cpuinfo}" "${broken}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "SDL CPUID probe changed; review the DOS compatibility patch")
    endif()
    # The asm writes 1 only when CPUID exists. +m preserves the initial zero
    # on CPUs without CPUID; =m lets GCC eliminate that initialization.
    string(REPLACE "${broken}" ": \"+m\" (has_CPUID)" cpuinfo "${cpuinfo}")
    set(patched "${CMAKE_CURRENT_BINARY_DIR}/sdl_dos/SDL_cpuinfo.c")
    file(CONFIGURE OUTPUT "${patched}"
        CONTENT "/* Phase Runner alteration: preserve CPUID probe initialization. */\n${cpuinfo}"
        @ONLY)

    get_target_property(sources SDL3-static SOURCES)
    list(FIND sources "${original}" source_index)
    if(source_index EQUAL -1)
        message(FATAL_ERROR "SDL cpuinfo source missing from SDL3-static")
    endif()
    list(REMOVE_ITEM sources "${original}")
    set_property(TARGET SDL3-static PROPERTY SOURCES "${sources}")
    target_sources(SDL3-static PRIVATE "${patched}")
    set_source_files_properties("${patched}" TARGET_DIRECTORY SDL3-static PROPERTIES
        INCLUDE_DIRECTORIES "${REMAKE_SDL_SOURCE}/src/cpuinfo")
endfunction()

