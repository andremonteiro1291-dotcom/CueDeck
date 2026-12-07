# Deriva a versão do CueDeck a partir de tags Git (marco retroactivo v0.9.0).
# Formato de saída:
#   CUEDECK_VERSION_BASE  — major.minor.patch (ex. 0.9.0) para project()/MSI/WiX
#   CUEDECK_VERSION_FULL  — SemVer com metadata de commits (ex. 0.9.0 ou 0.9.0+3)
#   CUEDECK_GIT_DESCRIBE  — saída bruta de git describe
#
# Convenção: tags anotadas `vMAJOR.MINOR.PATCH`. Commits desde a tag → `+N`.

set(CUEDECK_VERSION_FALLBACK "0.9.0")
set(CUEDECK_VERSION_BASE "${CUEDECK_VERSION_FALLBACK}")
set(CUEDECK_VERSION_FULL "${CUEDECK_VERSION_FALLBACK}")
set(CUEDECK_GIT_DESCRIBE "")
set(CUEDECK_GIT_COMMITS_SINCE_TAG "0")

find_package(Git QUIET)
if(GIT_FOUND AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
  execute_process(
    COMMAND "${GIT_EXECUTABLE}" describe --tags --long --match "v[0-9]*" --dirty
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    OUTPUT_VARIABLE _cuedeck_describe
    ERROR_VARIABLE _cuedeck_describe_err
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE _cuedeck_describe_rc
  )
  if(_cuedeck_describe_rc EQUAL 0 AND _cuedeck_describe)
    set(CUEDECK_GIT_DESCRIBE "${_cuedeck_describe}")
    # Exemplos: v0.9.0-0-g4d10d4c  |  v0.9.0-3-gabcdef0  |  v0.9.0-3-gabcdef0-dirty
    if(_cuedeck_describe MATCHES "^v([0-9]+\\.[0-9]+\\.[0-9]+)-([0-9]+)-g[0-9a-fA-F]+(-dirty)?$")
      set(CUEDECK_VERSION_BASE "${CMAKE_MATCH_1}")
      set(CUEDECK_GIT_COMMITS_SINCE_TAG "${CMAKE_MATCH_2}")
      if(CUEDECK_GIT_COMMITS_SINCE_TAG STREQUAL "0")
        set(CUEDECK_VERSION_FULL "${CUEDECK_VERSION_BASE}")
      else()
        set(CUEDECK_VERSION_FULL "${CUEDECK_VERSION_BASE}+${CUEDECK_GIT_COMMITS_SINCE_TAG}")
      endif()
      if(CMAKE_MATCH_3 STREQUAL "-dirty")
        if(CUEDECK_VERSION_FULL MATCHES "\\+")
          set(CUEDECK_VERSION_FULL "${CUEDECK_VERSION_FULL}.dirty")
        else()
          set(CUEDECK_VERSION_FULL "${CUEDECK_VERSION_FULL}+dirty")
        endif()
      endif()
    else()
      message(WARNING "CueDeckGitVersion: describe inesperado '${_cuedeck_describe}'; a usar fallback ${CUEDECK_VERSION_FALLBACK}")
    endif()
  else()
    message(STATUS "CueDeckGitVersion: sem tag v* (ou git describe falhou); fallback ${CUEDECK_VERSION_FALLBACK}")
  endif()
else()
  message(STATUS "CueDeckGitVersion: Git indisponível; fallback ${CUEDECK_VERSION_FALLBACK}")
endif()

message(STATUS "CueDeck version: ${CUEDECK_VERSION_FULL} (base ${CUEDECK_VERSION_BASE}, describe '${CUEDECK_GIT_DESCRIBE}')")
