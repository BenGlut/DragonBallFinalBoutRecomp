/* HD Textures (from your disc): before the game starts, make the texture pack
 * with tools/assets/dbfb_hdpack.py from the disc the player selected, then load
 * it. The launcher shows the progress and a Cancel button; a pack that is up to
 * date costs one small file read.
 *
 * The pack has its own folder and is loaded from there, whatever folder the
 * player chose in psx.enhancement.hd-textures. With both switches on, that one
 * is activated after this one and its folder is used, unless it holds no
 * picture: the framework makes an empty one when nothing was chosen.
 *
 * Taken from Micro Machines V3 (BenGlut/MicroMachinesV3Recomp, 0.11.1,
 * mmv3_hd_textures.cpp); activate() comes from Grand Theft Auto
 * (BenGlut/GrandTheftAutoRecomp).
 *
 * The step runs on the launcher's worker thread: SDL's process and IOStream
 * calls used here are documented as safe from any thread. */
#include <SDL3/SDL.h>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "gpu_hd_textures.h"
#include "mod_packages.h"
#include "mod_plugins.h"
#include "psx_path_utf8.h"

namespace fs = std::filesystem;
using namespace PSXRecompV4;

/* Set by the build; without them the tool is looked for beside the game, with the usual Python names. */
#ifndef DBFB_PYTHON
#define DBFB_PYTHON "python3"
#endif
#ifndef DBFB_SOURCE_DIR
#define DBFB_SOURCE_DIR ""
#endif

namespace {

constexpr const char* kTool = "dbfb_hdpack.py";
constexpr int kToolVersion = 5; /* VERSION in dbfb_hdpack.py */

struct Pack {
    bool present = false, ours = false, ai_failed = false;
    int version = 0, passes = 0;
};

Pack read_pack(const fs::path& dir) {
    Pack pack;
    std::error_code ec;
    const fs::path images = dir / "dbfb-texture-replacements";
    pack.present = fs::is_directory(images, ec) && !fs::is_empty(images, ec);
    std::ifstream file(dir / "Hashes.ini");
    std::string line;
    while (std::getline(file, line) && !line.empty() && line[0] == ';') {
        if (line.find("made by dbfb_hdpack.py") != std::string::npos) pack.ours = true;
        const size_t version = line.find("version="), passes = line.find("passes=");
        if (version != std::string::npos) pack.version = std::atoi(line.c_str() + version + 8);
        if (passes != std::string::npos) pack.passes = std::atoi(line.c_str() + passes + 7);
        if (line.find("ai=failed") != std::string::npos) pack.ai_failed = true;
    }
    return pack;
}

/* In 0.1.0 the pack was in SLES-03735, the folder of the player's packs.
 * Kept for activate(), which gets no context. */
fs::path pack_dir;

const fs::path& pack_folder(const ModPrepareContext& context) {
    return pack_dir = context.application_dir / "mods" / "texture-packs" / "SLES-03735-dualpass";
}

bool up_to_date(const Pack& pack, bool want_ai) {
    if (!pack.present) return false;
    if (!pack.ours) return true; /* the player's own pack: never touched */
    if (pack.version != kToolVersion) return false;
    return !want_ai || pack.passes == 2 || pack.ai_failed;
}

fs::path find_tool(const fs::path& app) {
    std::error_code ec;
    for (const fs::path& dir : {app / ".." / "tools" / "assets", app / "tools" / "assets",
                                fs::u8path(DBFB_SOURCE_DIR) / "tools" / "assets"})
        if (fs::is_regular_file(dir / kTool, ec)) return dir / kTool;
    return {};
}

SDL_Process* start(const std::vector<std::string>& args) {
    std::vector<const char*> argv;
    for (const std::string& arg : args) argv.push_back(arg.c_str());
    argv.push_back(nullptr);
    const SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, argv.data());
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_APP);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_TO_STDOUT_BOOLEAN, true);
#ifdef _WIN32
    /* No console window. Elsewhere this flag would lose the exit code. */
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true);
#endif
    SDL_Process* process = SDL_CreateProcessWithProperties(props);
    SDL_DestroyProperties(props);
    return process;
}

/* The Python that built the game, then the usual names. */
SDL_Process* start_tool(std::vector<std::string> args) {
    std::vector<std::string> pythons;
    if (const char* env = std::getenv("RETCOMM_PYTHON")) pythons.push_back(env);
    pythons.insert(pythons.end(), {DBFB_PYTHON, "python3", "python"});
    for (const std::string& python : pythons) {
        args[0] = python;
        if (SDL_Process* process = start(args)) return process;
    }
    return nullptr;
}

/* Closing the tool's stdin asks it to stop: it ends its own helpers and removes
 * its unfinished files. Kill it only if it does not answer. */
void stop(SDL_Process* process) {
    if (SDL_IOStream* in = SDL_GetProcessInput(process)) SDL_CloseIO(in);
    for (int i = 0; i < 50; ++i) {
        if (SDL_WaitProcess(process, false, nullptr)) return;
        SDL_Delay(100);
    }
    SDL_KillProcess(process, true);
    SDL_WaitProcess(process, true, nullptr);
}

bool run_tool(SDL_Process* process, const ModPrepareProgress& progress, std::string& reason) {
    SDL_IOStream* out = SDL_GetProcessOutput(process);
    float fraction = -1.0f;
    std::string text = "Starting", line, last;
    for (;;) {
        char buffer[512];
        const size_t size = out ? SDL_ReadIO(out, buffer, sizeof buffer) : 0;
        for (size_t i = 0; i < size; ++i) {
            if (buffer[i] != '\n') { line += buffer[i]; continue; }
            if (!line.empty() && line.back() == '\r') line.pop_back();
            const size_t space = line.find(' ');
            if (line[0] == '@' && space != std::string::npos) {
                fraction = (float)std::atof(line.c_str() + 1);
                text = line.substr(space + 1);
            } else if (!line.empty()) {
                last = line;
                std::fprintf(stderr, "dbfb_hdpack: %s\n", line.c_str());
            }
            line.clear();
        }
        if (!progress(fraction, text)) {
            stop(process);
            reason = "Canceled. Press Play to try again, or turn HD Textures off.";
            return false;
        }
        if (size) continue;
        if (SDL_GetIOStatus(out) != SDL_IO_STATUS_NOT_READY && SDL_WaitProcess(process, false, nullptr)) {
            /* The tool's last step; SDL gives no exit code for a background process. */
            if (fraction >= 1.0f) return true;
            reason = "The HD pack could not be made: " + (last.empty() ? "the tool stopped" : last) +
                     "\nTurn HD Textures off to play without it.";
            return false;
        }
        SDL_Delay(50);
    }
}

/* The player stopped the update of a pack: play with the old one until the
 * program ends. The tool replaces a pack only when the new one is complete.
 * After Cancel the launcher shows a text of its own, so ours says it before. */
std::atomic<bool> later{false};

bool make(const ModPrepareContext& context, const fs::path& pack, bool want_ai, const ModPrepareProgress& progress,
          std::string& reason) {
    const fs::path tool = find_tool(context.application_dir);
    if (tool.empty()) {
        reason = "tools/assets/dbfb_hdpack.py is missing. Turn HD Textures off to play without it.";
        return false;
    }
    std::vector<std::string> args = {"", "-I", "-B", psx_path::utf8(tool), psx_path::utf8(context.disc_path),
                                     "--out", psx_path::utf8(pack), "--launcher",
                                     "--moved-from", psx_path::utf8(pack.parent_path() / "SLES-03735")};
    if (want_ai) args.insert(args.end(), {"--ai", "--ai-cache", psx_path::utf8(context.cache_root / "dbfb-hd")});
    SDL_Process* process = start_tool(std::move(args));
    if (!process) {
        reason = "Python 3 was not found. Install it, or turn HD Textures off to play without it.";
        return false;
    }
    const bool ok = run_tool(process, progress, reason);
    SDL_DestroyProcess(process);
    return ok;
}

bool prepare(const ModPrepareContext& context, std::map<std::string, fs::path>&, std::string& reason) {
    const fs::path pack = pack_folder(context);
    /* The hidden "ai" input exists only while the option is on (see the manifest). */
    const bool want_ai = context.inputs.count("ai") != 0;
    const Pack old = read_pack(pack);
    if (up_to_date(old, want_ai) || (old.present && later)) return true;
    if (!context.progress) { /* netplay, or no launcher: never hold the start without a progress view */
        std::fprintf(stderr, "dbfb.hd-textures: the pack is not ready; start once from the launcher to make it\n");
        return true;
    }
    if (!old.present) return make(context, pack, want_ai, context.progress, reason);
    bool canceled = false;
    const auto progress = [&](float fraction, const std::string& text) {
        if (!context.progress(fraction, "Making a better HD pack. To play now with the one you have: Cancel, then Play.\n" + text)) canceled = true;
        return !canceled;
    };
    if (make(context, pack, want_ai, progress, reason)) return true;
    later = true;
    if (!canceled) {
        std::fprintf(stderr, "dbfb.hd-textures: %s; the pack that is there is used\n", reason.c_str());
        return true;
    }
    return false;
}

bool cached(const ModPrepareContext& context, std::map<std::string, fs::path>&, std::string& reason) {
    const Pack pack = read_pack(pack_folder(context));
    if (up_to_date(pack, context.inputs.count("ai") != 0) || (pack.present && later)) return true;
    reason = "the HD pack is not ready";
    return false;
}

bool checked = false;

void load() {
    char error[512] = "";
    const std::string root = psx_path::utf8(pack_dir);
    if (gpu_hd_textures_configure(root.c_str(), 1, 0, error, sizeof error))
        std::fprintf(stdout, "dbfb.hd-textures: %s\n", root.c_str());
    else
        std::fprintf(stderr, "dbfb.hd-textures: %s\n", error);
}

void activate() {
    checked = false;
    if (!pack_dir.empty() && read_pack(pack_dir).present) load();
}

/* Once, on the first picture: every package has been activated by then. */
void vblank() {
    if (checked) return;
    checked = true;
    GpuHdTextureDiag info{};
    gpu_hd_textures_get_diag(&info);
    if (!info.replacements || info.dump || info.replacement_count) return;
    if (pack_dir.empty() || !read_pack(pack_dir).present) return;
    std::fprintf(stdout, "dbfb.hd-textures: no picture in the folder of HD Texture Packs, using the pack made from the disc\n");
    load();
}

const bool registered = mod_register_media_preparer("dbfb.hd-textures", prepare, cached) &&
                        psx_mod_register_activation_plugin("dbfb.hd-textures", activate) &&
                        psx_mod_register_vblank_plugin("dbfb.hd-textures", vblank);

} // namespace
