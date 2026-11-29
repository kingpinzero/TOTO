// TOTO - Prism Arts Rally Collection: game picker.
//
// Shows the collection logo and the two games. Picking one starts that
// game's own executable (TOTO-Africa / TOTO-Europe), which opens its
// launcher with the graphics settings and mods, then this window closes.
//
// Controls: mouse, Left/Right + Enter, or a gamepad (D-pad/stick + A/Cross).
// The last choice is remembered in toto_launcher.ini next to the executable.

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl3.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <objbase.h>
#include <shlobj.h>
#include <shobjidl.h>
#ifdef _MSC_VER
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "uuid.lib")
#pragma comment(lib, "shell32.lib")
#endif
#else
#include <unistd.h>
#include <sys/wait.h>
#endif

namespace {

struct Texture { GLuint id = 0; int w = 0, h = 0; };

struct Game {
    const char* title;
    const char* year;
    const char* subtitle;
    const char* exe;        // without extension
    const char* cover;      // bundled asset file (toto_assets/)
    const char* user_cover; // the player's own scan, in <project>/covers/
    const char* serial;     // disc serial: the game launcher's artwork/<serial>/
    const char* dir;        // the game's own folder under build-release/
    const char* disc;       // its disc image in <project>/dumps/
    ImVec4 accent;
    Texture tex;
};

Game g_games[2] = {
    { "Rally de Africa", "1998", "",
      "TOTO-Africa", "cover_africa.png", "africa.png", "SLPS-01601",
      "Africa", "Rally de Africa (Japan).cue",
      ImVec4(0.98f, 0.45f, 0.13f, 1.0f), {} },
    { "Rally de Europe", "2000", "",
      "TOTO-Europe", "cover_europe.png", "europe.png", "SLPS-02679",
      "Europe", "Rally de Europe (Japan).cue",
      ImVec4(0.16f, 0.62f, 0.98f, 1.0f), {} },
};

std::string g_base;  // executable directory, with trailing separator
SDL_Window* g_win = nullptr;

std::string asset(const char* name) { return g_base + "toto_assets/" + name; }

// The player's covers live in ONE place, <project>/covers/ (the exe runs from
// <project>/build-release/); the copies in toto_assets/ are only a fallback.
std::string user_cover(const Game& g) { return g_base + "../covers/" + g.user_cover; }
bool file_exists(const std::string& p) { std::error_code ec; return std::filesystem::is_regular_file(p, ec); }
std::string cover_path(const Game& g) {
    const std::string u = user_cover(g);
    return file_exists(u) ? u : asset(g.cover);
}

// The game's own launcher reads artwork/<serial>/front.png (and the copy under
// assets/): refresh both from covers/ right before starting the game, so a
// cover added after the build shows up without rebuilding.
void sync_cover(const Game& g) {
    const std::string src = cover_path(g);
    if (!file_exists(src)) return;
    for (const char* sub : {"/artwork/", "/assets/artwork/"}) {
        std::error_code ec;
        const std::filesystem::path d = std::filesystem::path(g_base + g.dir + sub) / g.serial;
        std::filesystem::create_directories(d, ec);
        std::filesystem::copy_file(src, d / "front.png",
                                   std::filesystem::copy_options::overwrite_existing, ec);
    }
}

// The game's launcher remembers the disc it last used in settings.toml (and
// disc.cfg), often as an absolute path. Renaming or moving the project folder
// leaves that path pointing nowhere and the game asks for the disc again. If
// the remembered disc is gone and the project's dumps/ has it, point the game
// back there.
void repair_disc_setting(const Game& g) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path game_dir = fs::path(g_base + g.dir);
    // <project>/dumps/<disc>, as a full path computed now: correct wherever
    // the project lives today, and unambiguous for every part of the runtime.
    const fs::path dump = fs::weakly_canonical(fs::path(g_base) / ".." / "dumps" / g.disc, ec);
    if (ec || !fs::is_regular_file(dump, ec)) return;           // nothing better to offer
    const std::string rel = dump.generic_string();
    auto stale = [&](const std::string& v) {
        if (v.empty()) return true;
        fs::path p(v);
        if (p.is_relative()) p = game_dir / p;
        return !fs::is_regular_file(p, ec);
    };
    {   // disc.cfg: a single path.
        const fs::path cfg = game_dir / "disc.cfg";
        std::ifstream in(cfg);
        std::string line;
        if (in && std::getline(in, line)) {
            while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
            in.close();
            if (stale(line)) { std::ofstream out(cfg, std::ios::trunc); out << rel << "\n"; }
        }
    }
    // settings.toml: the `path` key of the [disc] table.
    const fs::path st = game_dir / "settings.toml";
    std::ifstream in(st);
    if (!in) return;
    std::stringstream buf; buf << in.rdbuf(); in.close();
    std::string out, line, table;
    bool changed = false;
    std::istringstream lines(buf.str());
    while (std::getline(lines, line)) {
        std::string t = line;
        if (!t.empty() && t.back() == '\r') t.pop_back();
        const size_t f = t.find_first_not_of(" \t");
        if (f != std::string::npos && t[f] == '[') table = t.substr(f);
        if (table.rfind("[disc]", 0) == 0 && f != std::string::npos && t.compare(f, 4, "path") == 0 &&
            (t.size() == f + 4 || t[f + 4] == ' ' || t[f + 4] == '=')) {
            const size_t q1 = t.find('"'), q2 = t.rfind('"');
            const std::string v = (q1 != std::string::npos && q2 > q1) ? t.substr(q1 + 1, q2 - q1 - 1) : "";
            if (stale(v)) { line = "path = \"" + rel + "\""; changed = true; }
        }
        out += line + "\n";
    }
    if (changed) { std::ofstream o(st, std::ios::trunc); o << out; }
}

Texture load_texture(const std::string& path) {
    Texture t;
    int n = 0;
    unsigned char* px = stbi_load(path.c_str(), &t.w, &t.h, &n, 4);
    if (!px) { SDL_Log("TOTO: cannot load %s", path.c_str()); return t; }
    glGenTextures(1, &t.id);
    glBindTexture(GL_TEXTURE_2D, t.id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, t.w, t.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    stbi_image_free(px);
    return t;
}

int load_last_choice() {
    FILE* f = std::fopen((g_base + "toto_launcher.ini").c_str(), "r");
    if (!f) return 0;
    int v = 0;
    if (std::fscanf(f, "last=%d", &v) != 1) v = 0;
    std::fclose(f);
    return (v == 1) ? 1 : 0;
}

void save_last_choice(int v) {
    FILE* f = std::fopen((g_base + "toto_launcher.ini").c_str(), "w");
    if (!f) return;
    std::fprintf(f, "last=%d\n", v);
    std::fclose(f);
}

bool launch(const Game& g) {
    sync_cover(g);
    repair_disc_setting(g);
#ifdef _WIN32
    std::string dir = g_base + g.dir + "\\";
    std::string exe = dir + g.exe + ".exe";
    std::wstring wexe(exe.begin(), exe.end());
    std::wstring wdir(dir.begin(), dir.end());
    std::wstring cmd = L"\"" + wexe + L"\"";
    STARTUPINFOW si; PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof si); si.cb = sizeof si; ZeroMemory(&pi, sizeof pi);
    // Inherited by the game: its launcher then shows a "< TOTO" button.
    SetEnvironmentVariableW(L"TOTO_COLLECTION", L"1");
    if (!CreateProcessW(wexe.c_str(), &cmd[0], nullptr, nullptr, FALSE, 0, nullptr,
                        wdir.c_str(), &si, &pi)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "TOTO",
            (std::string("Cannot start ") + g.dir + "\\" + g.exe + ".exe\nRun build_windows.bat first.").c_str(), nullptr);
        return false;
    }
    CloseHandle(pi.hThread);
    // Step aside while the game runs and come back when it closes: the
    // collection is where the other game is picked.
    SDL_HideWindow(g_win);
    while (WaitForSingleObject(pi.hProcess, 50) == WAIT_TIMEOUT) SDL_PumpEvents();
    CloseHandle(pi.hProcess);
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    SDL_ShowWindow(g_win);
    SDL_RaiseWindow(g_win);
    return true;
#else
    std::string dir = g_base + g.dir + "/";
    std::string exe = dir + g.exe;
    pid_t pid = fork();
    if (pid == 0) {
        if (chdir(dir.c_str()) != 0) _exit(127);
        setenv("TOTO_COLLECTION", "1", 1);
        execl(exe.c_str(), exe.c_str(), (char*)nullptr);
        _exit(127);
    }
    if (pid <= 0) return false;
    SDL_HideWindow(g_win);
    int status = 0;
    while (waitpid(pid, &status, WNOHANG) == 0) { SDL_PumpEvents(); SDL_Delay(50); }
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    SDL_ShowWindow(g_win);
    SDL_RaiseWindow(g_win);
    return true;
#endif
}

// Puts "TOTO.lnk" on the user's desktop, pointing at this launcher (icon included).
bool create_desktop_shortcut(std::string& msg) {
#ifdef _WIN32
    wchar_t self[MAX_PATH];
    if (!GetModuleFileNameW(nullptr, self, MAX_PATH)) { msg = "Percorso di TOTO.exe non trovato."; return false; }
    std::wstring dir(self);
    dir = dir.substr(0, dir.find_last_of(L"\\/"));
    PWSTR desk = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_Desktop, 0, nullptr, &desk))) { msg = "Cartella Desktop non trovata."; return false; }
    std::wstring lnk = std::wstring(desk) + L"\\TOTO.lnk";
    CoTaskMemFree(desk);
    HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool ok = false;
    IShellLinkW* sl = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&sl))) {
        sl->SetPath(self);
        sl->SetWorkingDirectory(dir.c_str());
        sl->SetIconLocation(self, 0);
        sl->SetDescription(L"TOTO - Prism Arts Rally Collection");
        IPersistFile* pf = nullptr;
        if (SUCCEEDED(sl->QueryInterface(IID_IPersistFile, (void**)&pf))) {
            ok = SUCCEEDED(pf->Save(lnk.c_str(), TRUE));
            pf->Release();
        }
        sl->Release();
    }
    if (SUCCEEDED(init)) CoUninitialize();
    msg = ok ? "Collegamento \"TOTO\" creato sul desktop." : "Impossibile creare il collegamento.";
    return ok;
#else
    msg = "Disponibile solo su Windows.";
    return false;
#endif
}

// Draw an image fitted (contain) inside [p0, p1].
void image_fit(ImDrawList* dl, const Texture& t, ImVec2 p0, ImVec2 p1, ImU32 tint = IM_COL32_WHITE) {
    if (!t.id || t.w <= 0 || t.h <= 0) return;
    float bw = p1.x - p0.x, bh = p1.y - p0.y;
    float s = std::fmin(bw / (float)t.w, bh / (float)t.h);
    float w = t.w * s, h = t.h * s;
    ImVec2 a(p0.x + (bw - w) * 0.5f, p0.y + (bh - h) * 0.5f);
    dl->AddImage((ImTextureID)(intptr_t)t.id, a, ImVec2(a.x + w, a.y + h), ImVec2(0, 0), ImVec2(1, 1), tint);
}

ImU32 col(ImVec4 c, float a = 1.0f) { return ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, c.w * a)); }

}  // namespace

int main(int, char**) {
    const char* bp = SDL_GetBasePath();
    g_base = bp ? bp : "./";

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_Window* win = g_win = SDL_CreateWindow("TOTO - Prism Arts Rally Collection", 1280, 760,
                                       SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!win) { std::fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError()); return 1; }
    SDL_GLContext gl = SDL_GL_CreateContext(win);
    SDL_GL_MakeCurrent(win, gl);
    SDL_GL_SetSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    ImFont* f_title = io.Fonts->AddFontFromFileTTF(asset("LatoLatin-Bold.ttf").c_str(), 34.0f);
    ImFont* f_body = io.Fonts->AddFontFromFileTTF(asset("LatoLatin-Regular.ttf").c_str(), 19.0f);
    ImFont* f_year = io.Fonts->AddFontFromFileTTF(asset("LatoLatin-Bold.ttf").c_str(), 22.0f);
    if (!f_title) f_title = io.Fonts->AddFontDefault();
    if (!f_body) f_body = f_title;
    if (!f_year) f_year = f_title;
    ImGui_ImplSDL3_InitForOpenGL(win, gl);
    ImGui_ImplOpenGL3_Init("#version 330");

    Texture logo = load_texture(asset("logo.png"));
    for (Game& g : g_games) g.tex = load_texture(cover_path(g));

    int sel = load_last_choice();
    float anim[2] = { 0, 0 };
    int launched = -1;
    std::string toast; float toast_until = 0.0f;
    bool running = true;
    Uint64 t0 = SDL_GetTicks();

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            ImGui_ImplSDL3_ProcessEvent(&e);
            if (e.type == SDL_EVENT_QUIT) running = false;
            if (e.type == SDL_EVENT_GAMEPAD_ADDED) SDL_OpenGamepad(e.gdevice.which);
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                SDL_Keycode k = e.key.key;
                if (k == SDLK_LEFT || k == SDLK_A) sel = 0;
                if (k == SDLK_RIGHT || k == SDLK_D) sel = 1;
                if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) launched = sel;
                if (k == SDLK_ESCAPE) running = false;
            }
            if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                Uint8 b = e.gbutton.button;
                if (b == SDL_GAMEPAD_BUTTON_DPAD_LEFT) sel = 0;
                if (b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) sel = 1;
                if (b == SDL_GAMEPAD_BUTTON_SOUTH || b == SDL_GAMEPAD_BUTTON_START) launched = sel;
                if (b == SDL_GAMEPAD_BUTTON_EAST || b == SDL_GAMEPAD_BUTTON_BACK) running = false;
                if (b == SDL_GAMEPAD_BUTTON_NORTH) { create_desktop_shortcut(toast); toast_until = (SDL_GetTicks() - t0) / 1000.0f + 4.0f; }
            }
            if (e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION && e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX) {
                if (e.gaxis.value < -16000) sel = 0;
                if (e.gaxis.value > 16000) sel = 1;
            }
        }
        if (launched >= 0) {
            save_last_choice(launched);
            launch(g_games[launched]);   // returns when the game closes
            launched = -1;
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        ImVec2 ds = io.DisplaySize;
        ImDrawList* bg = ImGui::GetBackgroundDrawList();
        float t = (SDL_GetTicks() - t0) / 1000.0f;

        // Background: night-blue gradient with a soft glow under the logo.
        bg->AddRectFilledMultiColor(ImVec2(0, 0), ds, IM_COL32(10, 14, 30, 255), IM_COL32(10, 14, 30, 255),
                                    IM_COL32(4, 6, 14, 255), IM_COL32(4, 6, 14, 255));
        bg->AddCircleFilled(ImVec2(ds.x * 0.5f, ds.y * 0.20f), ds.x * 0.42f, IM_COL32(40, 70, 140, 40), 64);
        // Diagonal speed stripes.
        for (int i = 0; i < 6; i++) {
            float x = std::fmod(t * 60.0f + i * 260.0f, ds.x + 400.0f) - 200.0f;
            bg->AddQuadFilled(ImVec2(x, ds.y), ImVec2(x + 40, ds.y), ImVec2(x + 240, ds.y * 0.55f),
                              ImVec2(x + 200, ds.y * 0.55f), IM_COL32(60, 120, 220, 10));
        }

        // Logo.
        float logo_h = ds.y * 0.30f;
        image_fit(bg, logo, ImVec2(ds.x * 0.18f, ds.y * 0.025f), ImVec2(ds.x * 0.82f, ds.y * 0.025f + logo_h));

        // Cards.
        float top = ds.y * 0.36f, bottom = ds.y * 0.90f;
        float card_w = std::fmin(ds.x * 0.36f, (bottom - top) * 0.82f);
        float gap = ds.x * 0.05f;
        float x0 = (ds.x - (2 * card_w + gap)) * 0.5f;

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ds);
        ImGui::Begin("##root", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
                                            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        for (int i = 0; i < 2; i++) {
            Game& g = g_games[i];
            ImVec2 p0(x0 + i * (card_w + gap), top), p1(p0.x + card_w, bottom);
            ImGui::SetCursorScreenPos(p0);
            ImGui::PushID(i);
            bool clicked = ImGui::InvisibleButton("card", ImVec2(card_w, bottom - top));
            bool hovered = ImGui::IsItemHovered();
            ImGui::PopID();
            if (hovered) sel = i;
            if (clicked) launched = i;

            float target = (sel == i) ? 1.0f : 0.0f;
            anim[i] += (target - anim[i]) * std::fmin(1.0f, io.DeltaTime * 10.0f);
            float a = anim[i];
            float grow = 8.0f * a;
            ImVec2 q0(p0.x - grow, p0.y - grow), q1(p1.x + grow, p1.y + grow);

            // Glow + card body.
            for (int k = 6; k >= 1; k--)
                dl->AddRect(ImVec2(q0.x - k * 3, q0.y - k * 3), ImVec2(q1.x + k * 3, q1.y + k * 3),
                            col(g.accent, 0.05f * a * (7 - k)), 18.0f, 0, 3.0f);
            dl->AddRectFilled(q0, q1, IM_COL32(16, 20, 36, 235), 16.0f);
            dl->AddRect(q0, q1, col(g.accent, 0.35f + 0.65f * a), 16.0f, 0, 2.0f + 2.0f * a);

            // Cover.
            float pad = 16.0f;
            float text_h = 92.0f;
            ImU32 tint = ImGui::ColorConvertFloat4ToU32(ImVec4(0.65f + 0.35f * a, 0.65f + 0.35f * a, 0.65f + 0.35f * a, 1));
            if (g.tex.id) {
                image_fit(dl, g.tex, ImVec2(q0.x + pad, q0.y + pad), ImVec2(q1.x - pad, q1.y - text_h), tint);
            } else {
                // No cover supplied (the public repo ships none): an accent panel
                // with the year, and a hint where to put the user's own scan.
                ImVec2 c0(q0.x + pad, q0.y + pad), c1(q1.x - pad, q1.y - text_h);
                dl->AddRectFilledMultiColor(c0, c1, col(g.accent, 0.55f), col(g.accent, 0.35f),
                                            IM_COL32(16, 20, 36, 255), IM_COL32(16, 20, 36, 255));
                dl->AddRect(c0, c1, col(g.accent, 0.6f), 10.0f, 0, 2.0f);
                ImGui::PushFont(f_title);
                ImVec2 big = ImGui::CalcTextSize(g.year);
                float sc = 2.4f;
                dl->AddText(f_title, ImGui::GetFontSize() * sc,
                            ImVec2((c0.x + c1.x - big.x * sc) * 0.5f, (c0.y + c1.y - big.y * sc) * 0.5f),
                            IM_COL32(255, 255, 255, (int)(150 + 105 * a)), g.year);
                ImGui::PopFont();
                ImGui::PushFont(f_body);
                std::string hint = std::string("covers\\") + g.user_cover;
                ImVec2 hs2 = ImGui::CalcTextSize(hint.c_str());
                dl->AddText(ImVec2((c0.x + c1.x - hs2.x) * 0.5f, c1.y - hs2.y - 12.0f),
                            IM_COL32(200, 205, 220, 160), hint.c_str());
                ImGui::PopFont();
            }

            // Title, year, subtitle.
            float ty = q1.y - text_h + 6;
            ImGui::PushFont(f_title);
            ImVec2 ts = ImGui::CalcTextSize(g.title);
            dl->AddText(ImVec2((q0.x + q1.x - ts.x) * 0.5f, ty), IM_COL32(245, 245, 250, 255), g.title);
            ImGui::PopFont();
            ImGui::PushFont(f_year);
            ImVec2 ys = ImGui::CalcTextSize(g.year);
            dl->AddText(ImVec2((q0.x + q1.x - ys.x) * 0.5f, ty + 38), col(g.accent), g.year);
            ImGui::PopFont();
            (void)g.subtitle;
        }

        // Desktop shortcut button (top right) and its result line.
        {
            ImGui::PushFont(f_body);
            const char* lbl = "Crea collegamento sul desktop";
            ImVec2 ls = ImGui::CalcTextSize(lbl);
            ImVec2 bsz(ls.x + 28.0f, ls.y + 16.0f);
            ImGui::SetCursorScreenPos(ImVec2(ds.x - bsz.x - 20.0f, 18.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 10.0f);
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.10f, 0.14f, 0.28f, 0.85f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.18f, 0.30f, 0.58f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.98f, 0.75f, 0.10f, 1.0f));
            if (ImGui::Button(lbl, bsz)) { create_desktop_shortcut(toast); toast_until = t + 4.0f; }
            ImGui::PopStyleColor(3);
            ImGui::PopStyleVar();
            if (t < toast_until && !toast.empty()) {
                ImVec2 ts2 = ImGui::CalcTextSize(toast.c_str());
                dl->AddText(ImVec2(ds.x - ts2.x - 24.0f, 18.0f + bsz.y + 8.0f), IM_COL32(250, 210, 90, 255), toast.c_str());
            }
            ImGui::PopFont();
        }

        // Footer.
        ImGui::PushFont(f_body);
        const char* help = "Invio / A: scegli il gioco  -  Esc / B: esci  -  Y: collegamento  -  Chiudendo il gioco torni qui";
        ImVec2 hs = ImGui::CalcTextSize(help);
        dl->AddText(ImVec2((ds.x - hs.x) * 0.5f, ds.y * 0.94f), IM_COL32(150, 160, 185, 255), help);
        ImGui::PopFont();
        ImGui::End();

        ImGui::Render();
        int fbw = 0, fbh = 0;
        SDL_GetWindowSizeInPixels(win, &fbw, &fbh);
        glViewport(0, 0, fbw, fbh);
        glClearColor(0.02f, 0.03f, 0.06f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(win);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DestroyContext(gl);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
