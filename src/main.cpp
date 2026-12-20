#include "sdk_v3.hpp"
#include "window_mode.hpp"
#include "present.h"
#include "log.h"
#include "desktop.h"

namespace {
namespace win = swml_window::detail;
using win::at;
constexpr uint32_t supportedBuild = 0x6b21ad68;
constexpr uintptr_t populateSite = 0x1406ef9d0, applySite = 0x1406f0ad0;
constexpr uintptr_t showSite = 0x1406ef2c0, changedSite = 0x1406fade0;
constexpr uintptr_t addSite = 0x1408a4ea0;
constexpr int borderless = 2;

using Populate = void(*)(void*, void*, void*, uint32_t, void*);
using Apply = void(*)(void*, void*, void*, void*);
struct GameString { char* data; uint32_t length, capacity; };
using MakeString = GameString*(*)(GameString*, const char*);
using Add = void(*)(void*, void*, uint32_t, GameString*);
Populate populateOriginal{};
Apply applyOriginal{};
win::Show_t showOriginal{};
win::Changed_t changedOriginal{};
MakeString makeString{};
Add addChoice{};
win::Page page{};
DesktopWindow desktop;
bool enabled{}, ready{};

int& mode(void* tab) { return at<int>(tab, page.mode); }

void* selector(void* tab) {
    auto row = at<void*>(tab, page.row);
    return row ? at<void*>(row, page.choices) : nullptr;
}

bool hasBorderless(void* tab) {
    auto choices = selector(tab);
    return choices && at<uint32_t>(choices, 0x90) == 3;
}

void populate(void* tab, void* ui, void* resolutions, uint32_t count, void* settings) {
    populateOriginal(tab, ui, resolutions, count, settings);
    if (!ready) return;
    auto choices = selector(tab);
    if (!choices || at<uint32_t>(choices, 0x90) != 2) {
        swlog("Window Mode row changed, skipping extra choice");
        return;
    }
    // The native add function consumes its string using the game's allocator.
    GameString label{};
    makeString(&label, "Borderless");
    addChoice(choices, ui, borderless, &label);
}

void show(void* tab, void* settings, void* ui) {
    if (ready && enabled && mode(tab) == 0 && hasBorderless(tab)) mode(tab) = borderless;
    showOriginal(tab, settings, ui);
}

uint64_t changed(void* view, void* settings) {
    if (!ready || !enabled || !view || !at<uint8_t>(view, page.shown))
        return changedOriginal(view, settings);
    auto tab = at<void*>(view, page.tab);
    if (!tab || !hasBorderless(tab)) return changedOriginal(view, settings);
    // Compare against the game's saved zero without touching its live settings.
    int& value = mode(tab);
    const int pending = value;
    if (pending == borderless) value = 0;
    else if (pending == 0) value = borderless;
    const auto result = changedOriginal(view, settings);
    value = pending;
    return result;
}

void remember(bool next) {
    if (enabled == next) return;
    enabled = next;
    if (swml3::setting(L"display", L"borderless", next ? L"1" : L"0") != SWML_OK)
        swlog("Could not save Borderless preference");
}

void apply(void* tab, void* app, void* ui, void* settings) {
    if (!ready) return applyOriginal(tab, app, ui, settings);
    const bool next = mode(tab) == borderless;
    if (!next && !desktop.restore()) swlog("Could not restore window frame");
    // Apply copies the whole graphics tab into persistent game settings.
    if (next) mode(tab) = 0;
    applyOriginal(tab, app, ui, settings);
    if (next) mode(tab) = borderless;
    remember(next);
}

void present(HDC dc) {
    if (!ready || (!enabled && !desktop.owner)) return;
    HWND hwnd = WindowFromDC(dc);
    if (!hwnd || IsIconic(hwnd) || GetWindowThreadProcessId(hwnd, nullptr) != GetCurrentThreadId()) return;
    auto window = GetPropW(hwnd, L"GLFW");
    if (!window) return;
    // Leave exclusive fullscreen to GLFW, including on an external mode change.
    if (at<void*>(window, win::kMonitor)) {
        desktop.owner = nullptr;
        remember(false);
    } else if (!enabled) {
        desktop.restore();
    } else if (!desktop.fit(hwnd)) {
        swlog("Could not fit window to monitor, disabling Borderless");
        remember(false);
    }
}

bool setup() {
    mod_ported_to(supportedBuild);
    if (game_build() != supportedBuild) {
        mod_status("Unsupported Stormworks build, BorderlessWorks disabled");
        return false;
    }
    return true;
}

bool install() {
    size_t ns{}, nc{}, na{}, np{};
    const auto s = win::function(showSite, &ns), c = win::function(changedSite, &nc);
    const auto a = win::function(applySite, &na), p = win::function(populateSite, &np);
    win::Sites sites{};
    if (!s || !c || !a || !p || win::decode_page(s, ns, uintptr_t(s), c, nc, page) ||
        win::decode_apply(a, na, uintptr_t(a), sites)) return false;
    addChoice = game_ptr<Add>(addSite);
    makeString = reinterpret_cast<MakeString>(native_find_pattern(
        "48 89 5C 24 08 57 48 83 EC 20 33 C0 48 8B FA 48 89 01 48 8B D9 48 89 41 08 48 85 D2 75 13"));
    if (!makeString || !addChoice || np < 0x9b || p[0x96] != 0xe8 ||
        uintptr_t(p + 0x9b) + win::i32(p + 0x97) != uintptr_t(addChoice)) return false;
    enabled = swml2::boolean(L"display", L"borderless", false);
    if (!hook_game(applySite, (void*)apply, (void**)&applyOriginal) ||
        !hook_game(changedSite, (void*)changed, (void**)&changedOriginal) ||
        !hook_game(showSite, (void*)show, (void**)&showOriginal) ||
        !hook_game(populateSite, (void*)populate, (void**)&populateOriginal)) return false;
    present_add_callback(present);
    ready = true;
    return true;
}
ModSetup setupMod{setup};
HookRegistrar registerMod{{"Borderless window mode", true, install, HookSide::client}};
}
