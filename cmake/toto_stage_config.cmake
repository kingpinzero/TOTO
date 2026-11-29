# Copies a game config next to the exe. Disc paths written relative to the
# project ("dumps/...") are made absolute, because the runtime resolves them
# against the exe's folder, not the project folder.
#   cmake -DIN=<src toml> -DOUT=<dst toml> -DSRC=<project dir> -P toto_stage_config.cmake
file(READ "${IN}" _t)
file(TO_CMAKE_PATH "${SRC}" _src)
string(REPLACE "\"dumps/" "\"${_src}/dumps/" _t "${_t}")
string(REPLACE "'dumps/" "'${_src}/dumps/" _t "${_t}")
set(_old "")
if(EXISTS "${OUT}")
    file(READ "${OUT}" _old)
endif()
if(NOT _old STREQUAL _t)
    file(WRITE "${OUT}" "${_t}")
endif()
