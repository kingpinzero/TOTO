# Copies a game config next to its exe (build-release/<Game>/).
# Disc paths stay as written ("dumps/..."): the runtime resolves a config's
# relative paths against the PROJECT ROOT, found by walking up from the config
# to the folder holding CMakeLists.txt / .gitignore, so they keep working when
# the project folder is renamed or moved.
#   cmake -DIN=<src toml> -DOUT=<dst toml> -DSRC=<project dir> -P toto_stage_config.cmake
file(READ "${IN}" _t)
set(_old "")
if(EXISTS "${OUT}")
    file(READ "${OUT}" _old)
endif()
if(NOT _old STREQUAL _t)
    file(WRITE "${OUT}" "${_t}")
endif()
