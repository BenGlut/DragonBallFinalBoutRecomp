# The game is compiled on the player's computer, from their own disc (see README "Build from source").
cmake_minimum_required(VERSION 3.20)
set(PSXRECOMP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/psxrecomp" CACHE PATH "Path to psxrecomp")
if(NOT EXISTS "${PSXRECOMP_ROOT}/runtime/runtime.cmake")
    message(FATAL_ERROR "psxrecomp is missing. Run: git submodule update --init --recursive")
endif()

project(Dragon_Ball_Final_Bout LANGUAGES C CXX)

set(PSX_SETUP_WIZARD ON CACHE BOOL
    "First-run setup wizard + Generate & rebuild in the launcher" FORCE)
# The launcher shows a progress view while mods prepare their content. Our only
# preparer, dbfb_hd_textures.cpp, uses no UI, GL or main-thread service.
set(PSX_LAUNCHER_MOD_COMMIT_WORKER_SAFE ON CACHE BOOL
    "Run mod preparation on the launcher's worker, with progress" FORCE)
include("${PSXRECOMP_ROOT}/runtime/runtime.cmake")

# A program for players leaves out the engine's diagnostic recorders: one reads the whole video memory back at each field, and
# together they fill up to 600 MB of memory little by little. Set after runtime.cmake, whose release mode wants every BIOS
# translated already, which a setup kit cannot have. For development: -DPSX_BUILD_MODE=quick.
if(NOT PSX_BUILD_MODE AND NOT PSX_DEBUG_TOOLS)
    set(PSX_BUILD_MODE release)
endif()

psxrecomp_add_game_runtime(psx-runtime
    PRELOADED_MODS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/mods/preloaded"
    ENABLE_SETUP_WIZARD
    TCP_DEBUG_RELEASE   # opens no port by itself: only PSX_DEBUG_SERVER=1 or the TCP Debug Server mod, for the tests of a kit
    WINDOW_TITLE "Dragon Ball - Final Bout"
    EXE_NAME "Dragon_Ball_Final_Bout"
    DEFAULT_GAME_CONFIG_PATH "game.toml"
    MAX_PLAYERS 2
    APP_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/psxrecomp.ico"
    # Game C comes from the player's own disc (psxrecomp_cli.py generate), never committed.
    # The six MENU/STEP*.BIN files are the static overlay shard of aot/overlays.json.
    # GAME_OVERLAY_STATIC_C must stay before CODEGEN_SETUP_SOURCES (multi-value).
    GAME_OVERLAY_STATIC_C "${CMAKE_CURRENT_SOURCE_DIR}/generated/overlays_static.c"
    GEN_MARKER "generated/SLES_037.35_dispatch.c"
    GEN_FULL_GLOB "generated/SLES_037.35_full_*.c"
    CODEGEN_SETUP_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/codegen_setup.c"
)

# dbfb.hd-textures: the HD texture pack made from the player's disc by
# tools/assets/dbfb_hdpack.py, run with the Python that builds the game.
find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)
target_sources(psx-runtime PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/mods/plugins/dbfb_hd_textures.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/mods/plugins/dbfb_smooth.c")
set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/mods/plugins/dbfb_hd_textures.cpp" PROPERTIES
    COMPILE_DEFINITIONS "DBFB_PYTHON=\"${Python3_EXECUTABLE}\";DBFB_SOURCE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\"")

foreach(_cfg game.toml game_options.toml)
    add_custom_command(TARGET psx-runtime POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/${_cfg}" "$<TARGET_FILE_DIR:psx-runtime>/${_cfg}"
        VERBATIM)
endforeach()
