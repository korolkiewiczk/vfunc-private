# The same defaults are used from a checkout and a standalone source package.
get_filename_component(REMAKE_WORKSPACE "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(REMAKE_SDL_SOURCE "${REMAKE_WORKSPACE}/dependencies/sdl")
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)

function(remake_windows_app target)
  if(WIN32)
    # Only the game is a GUI executable; CTest utilities retain their console.
    set_property(TARGET ${target} PROPERTY WIN32_EXECUTABLE "$<NOT:$<CONFIG:Debug>>")
  endif()
endfunction()
