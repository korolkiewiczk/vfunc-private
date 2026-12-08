function(remake_web_shell)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set(shell "${CMAKE_CURRENT_BINARY_DIR}/web/shell.html")
  execute_process(COMMAND "${Python3_EXECUTABLE}" "${REMAKE_WORKSPACE}/tooling/remake/website.py"
    --project "${CMAKE_CURRENT_SOURCE_DIR}" --output "${shell}" --config "${CMAKE_BUILD_TYPE}"
    COMMAND_ERROR_IS_FATAL ANY)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/web/content.html"
    "${CMAKE_CURRENT_SOURCE_DIR}/web/game-adapter.js"
    "${CMAKE_CURRENT_SOURCE_DIR}/project.json"
    "${REMAKE_WORKSPACE}/tooling/remake/site/theme.css"
    "${REMAKE_WORKSPACE}/tooling/remake/site/viewport.js"
    "${REMAKE_WORKSPACE}/tooling/remake/website.py")
  set(REMAKE_WEB_SHELL "${shell}" PARENT_SCOPE)
endfunction()

