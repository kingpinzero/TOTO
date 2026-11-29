cmake_minimum_required(VERSION 3.20)
set(PSXRECOMP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/psxrecomp" CACHE PATH
    "Path to psxrecomp")
if(NOT EXISTS "${PSXRECOMP_ROOT}/runtime/runtime.cmake")
    message(FATAL_ERROR
        "PSXRecomp runtime is missing: ${PSXRECOMP_ROOT}/runtime/runtime.cmake\n"
        "This project expects the psxrecomp framework checkout at ${PSXRECOMP_ROOT}.\n"
        "Run: git submodule update --init --recursive\n"
        "If psxrecomp/ is not a submodule, set -DPSXRECOMP_ROOT=<path-to-psxrecomp>.")
endif()

project(TOTO LANGUAGES C CXX)

# --- Opt-in product surfaces (OFF by default in the framework) -------------
# Scaffold prompts / flags fill these. Without recomp-ui, PSX_RECOMP_UI is OFF.
# The wizard (WIZARD_CMAKE_BLOCK / ENABLE_SETUP_WIZARD) is the first-run disc
# picker; releases are compiled from the committed generated/ C, so it never
# needs to generate or rebuild anything on a player's machine.
# recomp-ui submodule present (PSX_RECOMP_UI defaults ON).
# Full netplay UI — enable after adding recomp-ui + testing:
# if(EXISTS "${PSXRECOMP_ROOT}/lib/recomp-net/CMakeLists.txt")
#     set(PSX_NETPLAY ON CACHE BOOL "…" FORCE)
# endif()
# First-run setup wizard — enable after testing:
# set(PSX_SETUP_WIZARD ON CACHE BOOL "…" FORCE)
add_compile_definitions(TOTO_NO_DESK_ICON)
include("${PSXRECOMP_ROOT}/runtime/runtime.cmake")

# This project's own mod catalog. The FRAMEWORK stages it -- together with its
# builtin psx.* packages -- into <exe-dir>/mods/bundled, and refuses to
# configure if a catalog exists here but is not declared. Shared Internal
# Resolution is included even with a builtin allowlist, enabled at 4x on fresh
# profiles, with 1x..32x choices; do not supply a title-local copy of that id.
# Never copy the catalog by hand: five titles did, and framework 4cc04be3's rename of the staged
# directory broke all five silently (bead beads-eio.3.101).
set(PSX_PRELOADED_MODS "${CMAKE_CURRENT_SOURCE_DIR}/mods/preloaded")
if(NOT IS_DIRECTORY "${PSX_PRELOADED_MODS}")
    set(PSX_PRELOADED_MODS "NONE")
endif()

# TOTO: each game gets its own copy of the catalog without the OTHER game's
# packages (today: the per-game cheats). The launcher lists every staged
# package, so Rally de Africa would otherwise show Rally de Europe's cheats.
# The copies are refreshed at configure time; the glob re-runs configure
# whenever a manifest changes.
file(GLOB_RECURSE _toto_mod_files CONFIGURE_DEPENDS "${PSX_PRELOADED_MODS}/*")
function(toto_game_mods out_var name skip_package)
    set(_dst "${CMAKE_CURRENT_BINARY_DIR}/toto_mods_${name}")
    file(REMOVE_RECURSE "${_dst}")
    file(COPY "${PSX_PRELOADED_MODS}/" DESTINATION "${_dst}"
         PATTERN "${skip_package}" EXCLUDE)
    set(${out_var} "${_dst}" PARENT_SCOPE)
endfunction()
if(NOT PSX_PRELOADED_MODS STREQUAL "NONE")
    toto_game_mods(TOTO_MODS_AFRICA africa toto.cheats.europe)
    toto_game_mods(TOTO_MODS_EUROPE europe toto.cheats.africa)
else()
    set(TOTO_MODS_AFRICA NONE)
    set(TOTO_MODS_EUROPE NONE)
endif()

# ---- Rally de Africa (SLPS-01601) ----
psxrecomp_add_game_runtime(psx-runtime
    PRELOADED_MODS_DIR "${TOTO_MODS_AFRICA}"
    # ENABLE_NETPLAY_IF_PRESENT
    # NETPLAY_LOBBY_URL "ws://netplay.retcomm.net:8765"
    # ENABLE_SETUP_WIZARD
    WINDOW_TITLE "Rally de Africa"
    EXE_NAME "TOTO-Africa"
    DEFAULT_GAME_CONFIG_PATH "game.toml"
    MAX_PLAYERS 2
    # TOTO: build the PGXP hook flavor so CPU loads/stores carry sub-pixel
    # precision (the road mesh copies GTE output through a vertex array).
    PGXP
    # TOTO: framework mods that make no sense for these titles.
    EXCLUDE_BUILTIN_MODS psx.integration.debug-server
        psx.enhancement.8mb-ram psx.enhancement.hd-textures
    # LAUNCHER_BOXART "${CMAKE_CURRENT_SOURCE_DIR}/launcher_assets/img/boxart.tga"
    APP_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/psxrecomp.ico"
    # Committed game C (psxrecomp_cli.py generate; git add generated). Release
    # CI configures with -DPSXRECOMP_REQUIRE_GAME_C=ON so a checkout without
    # it fails instead of building a setup host.
    GEN_MARKER "generated/SLPS_016.01_dispatch.c"
    GEN_FULL_GLOB "generated/SLPS_016.01_full_*.c"
    CODEGEN_SETUP_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/codegen_setup.c"
)

# ---- Rally de Europe (SLPS-02679) ----
psxrecomp_add_game_runtime(psx-runtime-europe
    PRELOADED_MODS_DIR "${TOTO_MODS_EUROPE}"
    # ENABLE_NETPLAY_IF_PRESENT
    # NETPLAY_LOBBY_URL "ws://netplay.retcomm.net:8765"
    # ENABLE_SETUP_WIZARD
    WINDOW_TITLE "Rally de Europe"
    EXE_NAME "TOTO-Europe"
    DEFAULT_GAME_CONFIG_PATH "TOTO-Europe.game.toml"
    MAX_PLAYERS 2
    # TOTO: build the PGXP hook flavor so CPU loads/stores carry sub-pixel
    # precision (the road mesh copies GTE output through a vertex array).
    PGXP
    # TOTO: framework mods that make no sense for these titles.
    EXCLUDE_BUILTIN_MODS psx.integration.debug-server
        psx.enhancement.8mb-ram psx.enhancement.hd-textures
    # LAUNCHER_BOXART "${CMAKE_CURRENT_SOURCE_DIR}/launcher_assets/img/boxart.tga"
    APP_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/psxrecomp.ico"
    # Committed game C (psxrecomp_cli.py generate; git add generated). Release
    # CI configures with -DPSXRECOMP_REQUIRE_GAME_C=ON so a checkout without
    # it fails instead of building a setup host.
    GEN_MARKER "generated_europe/SLPS_026.79_dispatch.c"
    GEN_FULL_GLOB "generated_europe/SLPS_026.79_full_*.c"
    CODEGEN_SETUP_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/codegen_setup_europe.c"
)

# TOTO native mod plugins (activated through mods/preloaded packages).
file(GLOB TOTO_MOD_PLUGIN_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/mods/*.c")
foreach(_toto_target psx-runtime psx-runtime-europe)
    target_sources(${_toto_target} PRIVATE ${TOTO_MOD_PLUGIN_SOURCES})
    target_include_directories(${_toto_target} PRIVATE "${PSXRECOMP_ROOT}/runtime/include")
endforeach()

# TOTO: each game lives in its own folder (build-release/Africa, .../Europe).
# The framework keeps settings.toml, disc.cfg, controls and mod options next to
# the exe; in one shared folder the two games overwrote each other's disc.
set_target_properties(psx-runtime PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/Africa")
set_target_properties(psx-runtime-europe PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/Europe")

# Stage each game's configs next to its exe. Disc paths written relative to the
# project ("dumps/...") are rewritten relative to the exe folder, so renaming or
# moving the project keeps working.
function(toto_stage_configs target)
    foreach(_cfg ${ARGN})
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_cfg}")
            add_custom_command(TARGET ${target} POST_BUILD
                COMMAND ${CMAKE_COMMAND}
                    "-DIN=${CMAKE_CURRENT_SOURCE_DIR}/${_cfg}"
                    "-DOUT=$<TARGET_FILE_DIR:${target}>/${_cfg}"
                    "-DSRC=${CMAKE_CURRENT_SOURCE_DIR}"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/toto_stage_config.cmake"
                COMMENT "Staging ${_cfg} for ${target}"
                VERBATIM)
        endif()
    endforeach()
endfunction()
toto_stage_configs(psx-runtime game.toml game_options.toml)
toto_stage_configs(psx-runtime-europe TOTO-Europe.game.toml game_options.toml)

# ---- TOTO.exe: collection game picker (logo + covers) ----
set(_TOTO_IMGUI "${CMAKE_CURRENT_SOURCE_DIR}/recomp-ui/src/third_party/imgui")
add_executable(toto-launcher WIN32
    launcher_toto/toto_launcher.cpp
    ${_TOTO_IMGUI}/imgui.cpp ${_TOTO_IMGUI}/imgui_draw.cpp
    ${_TOTO_IMGUI}/imgui_tables.cpp ${_TOTO_IMGUI}/imgui_widgets.cpp
    ${_TOTO_IMGUI}/backends/imgui_impl_sdl3.cpp
    ${_TOTO_IMGUI}/backends/imgui_impl_opengl3.cpp)
target_include_directories(toto-launcher PRIVATE "${_TOTO_IMGUI}" "${_TOTO_IMGUI}/backends"
    "${CMAKE_CURRENT_SOURCE_DIR}/recomp-ui/src/third_party")
find_package(OpenGL QUIET)
# Self-contained like the game exes: static SDL3 and C++ runtime on MinGW
# (otherwise Windows asks for libc++.dll / libunwind.dll / SDL3.dll).
if(WIN32 AND NOT MSVC AND TARGET SDL3::SDL3-static)
    target_link_libraries(toto-launcher PRIVATE SDL3::SDL3-static)
else()
    target_link_libraries(toto-launcher PRIVATE SDL3::SDL3)
endif()
if(WIN32 AND NOT MSVC)
    target_link_options(toto-launcher PRIVATE -static -static-libgcc -static-libstdc++)
    target_link_libraries(toto-launcher PRIVATE winpthread)
    target_link_libraries(toto-launcher PRIVATE ole32 uuid shell32)
endif()
if(OPENGL_FOUND)
    target_link_libraries(toto-launcher PRIVATE OpenGL::GL)
elseif(WIN32)
    target_link_libraries(toto-launcher PRIVATE opengl32)
endif()
set_target_properties(toto-launcher PROPERTIES OUTPUT_NAME "TOTO")
if(WIN32 AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/launcher_toto/toto.rc")
    target_sources(toto-launcher PRIVATE launcher_toto/toto.rc)
endif()
add_custom_command(TARGET toto-launcher POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/launcher_toto/assets"
        "$<TARGET_FILE_DIR:toto-launcher>/toto_assets"
    COMMENT "Staging TOTO launcher assets" VERBATIM)

# Covers for the game launchers, chosen by disc serial (artwork/<serial>/front.png).
foreach(_toto_art_dir artwork assets/artwork)
    add_custom_command(TARGET toto-launcher POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/launcher_toto/artwork"
            "$<TARGET_FILE_DIR:toto-launcher>/${_toto_art_dir}"
        COMMENT "Staging game covers (${_toto_art_dir})" VERBATIM)
endforeach()
