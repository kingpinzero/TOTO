# Copies a game config next to its exe. Disc paths written relative to the
# project ("dumps/...") are rewritten relative to the exe folder (for example
# "../../dumps/..."): the runtime resolves them against the exe's folder, and a
# relative path keeps working when the project folder is renamed or moved.
#   cmake -DIN=<src toml> -DOUT=<dst toml> -DSRC=<project dir> -P toto_stage_config.cmake
file(READ "${IN}" _t)
get_filename_component(_out_dir "${OUT}" DIRECTORY)
file(RELATIVE_PATH _rel "${_out_dir}" "${SRC}/dumps")
string(REPLACE "\"dumps/" "\"${_rel}/" _t "${_t}")
string(REPLACE "'dumps/" "'${_rel}/" _t "${_t}")
set(_old "")
if(EXISTS "${OUT}")
    file(READ "${OUT}" _old)
endif()
if(NOT _old STREQUAL _t)
    file(WRITE "${OUT}" "${_t}")
endif()
