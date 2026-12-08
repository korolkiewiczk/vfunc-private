# Native Windows-host compiler: do not mark native core tests cross-compiled.
set(CMAKE_SYSTEM_PROCESSOR x86_64)
get_filename_component(_workspace "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(CMAKE_C_COMPILER "${_workspace}/dependencies/windows-x64/bin/gcc.exe")
set(CMAKE_CXX_COMPILER "${_workspace}/dependencies/windows-x64/bin/g++.exe")
set(CMAKE_RC_COMPILER "${_workspace}/dependencies/windows-x64/bin/windres.exe")
# Identity belongs to the SHA-256-pinned distribution, verified by bootstrap.
# Avoid CMake 3.31's transient a.exe identity probe on Windows. ABI, pointer
# size, compiler-working and all subsequent feature/link checks remain real.
foreach(lang C CXX)
  set(CMAKE_${lang}_COMPILER_ID GNU)
  set(CMAKE_${lang}_COMPILER_VERSION 14.2.0)
  set(CMAKE_${lang}_COMPILER_ID_RUN TRUE)
  set(CMAKE_${lang}_PLATFORM_ID MinGW)
  set(CMAKE_${lang}_STANDARD_COMPUTED_DEFAULT 17)
  set(CMAKE_${lang}_EXTENSIONS_COMPUTED_DEFAULT ON)
endforeach()
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static -static-libgcc -static-libstdc++")
