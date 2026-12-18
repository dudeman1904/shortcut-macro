#include <Geode/Geode.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <gdr/gdr.hpp>
#include <algorithm>

using namespace geode::prelude;

struct MacroReplay : gdr::Replay<MacroReplay, gdr::Input<>> {
    MacroReplay() : Replay("ShortcutMacro", 1) {}
};

namespace {
    bool g_loaded = false;
    bool g_playing = false;
    size_t g_index = 0;
    int g_lastFrame = -1;
    MacroReplay g_replay;

    // Small popup, controlled by the "Show status indicator" setting.
    void notify(std::string const& msg, NotificationIcon icon = NotificationIcon::Info) {
        if (!Mod::get()->getSettingValue<bool>("show-indicator")) return;
        Notification::create(msg, icon, 1.5f)->show();
    }

    // The GDR result type differs between versions, so check it generically.
    template <typename R>
    bool resultOk(R const& r) {
        if constexpr (requires { r.isOk(); }) return r.isOk();
        else if constexpr (requires { r.has_value(); }) return r.has_value();
        else if constexpr (requires { static_cast<bool>(r); }) return static_cast<bool>(r);
        else return true;
    }

    // Loads the file chosen in the mod settings.
    // announce = show a popup with the result (false at game startup).
    void loadMacro(bool announce) {
        g_loaded = false;
        g_playing = false;

        auto path = Mod::get()->getSettingValue<std::filesystem::path>("macro-file");
        if (path.empty()) return;

        auto data = file::readBinary(path);
        if (!data) {
            log::warn("Tilde Macro: couldn't read {}", path.string());
            if (announce) notify("Macro: couldn't read file", NotificationIcon::Error);
            return;
        }

        auto res = MacroReplay::importData(data.unwrap());
        if (!resultOk(res)) {
            log::warn("Tilde Macro: invalid GDR2 file {}", path.string());
            if (announce) notify("Macro: invalid GDR2 file", NotificationIcon::Error);
            return;
        }

        g_replay = std::move(res.unwrap());

        // GDR stores P1 inputs then P2 inputs, so sort by frame after loading.
        std::stable_sort(g_replay.inputs.begin(), g_replay.inputs.end(),
            [](auto const& a, auto const& b) { return a.frame < b.frame; });

        g_loaded = true;
        log::info("Tilde Macro: loaded {} inputs", g_replay.inputs.size());
        if (announce) notify(fmt::format("Macro loaded ({} inputs)", g_replay.inputs.size()), NotificationIcon::Success);
    }
}

// Load at startup and reload whenever the setting changes.
$execute {
    loadMacro(false);
    listenForSettingChanges<std::filesystem::path>("macro-file", [](std::filesystem::path) {
        loadMacro(true);
    });
}

class $modify(TildeKeys, CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool repeat, double timestamp) {
        if (down && !repeat) {
            if (Mod::get()->getSettingValue<bool>("debug-keys")) {
                Notification::create(fmt::format("Key code: {}", static_cast<int>(key)), NotificationIcon::Info, 0.8f)->show();
            }

            if (static_cast<int64_t>(key) == Mod::get()->getSettingValue<int64_t>("key-code")) {
                auto pl = PlayLayer::get();
                if (!pl) {
                    notify("Macro: not in a level", NotificationIcon::Warning);
                } else if (!g_loaded) {
                    notify("Macro: no macro loaded (pick a file in settings)", NotificationIcon::Warning);
                } else if (g_playing) {
                    g_playing = false;
                    notify("Macro stopped", NotificationIcon::Info);
                } else {
                    g_playing = true;
                    g_index = 0;
                    g_lastFrame = -1;
                    pl->resetLevelFromStart();
                    notify("Macro playing", NotificationIcon::Success);
                }
                if (pl && g_loaded) return true;
            }
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, repeat, timestamp);
    }
};

class $modify(TildeBase, GJBaseGameLayer) {
    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        auto* pl = static_cast<GJBaseGameLayer*>(PlayLayer::get());
        if (g_playing && pl == static_cast<GJBaseGameLayer*>(this)) {
            int frame = m_gameState.m_currentProgress;
            if (frame < g_lastFrame) g_index = 0; // level restarted (e.g. after dying)
            g_lastFrame = frame;

            auto& inputs = g_replay.inputs;
            while (g_index < inputs.size() && (int)inputs[g_index].frame <= frame) {
                auto& in = inputs[g_index];
                this->handleButton(in.down, static_cast<int>(in.button), !in.player2);
                g_index++;
            }
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};

class $modify(TildePlay, PlayLayer) {
    void onQuit() {
        g_playing = false;
        PlayLayer::onQuit();
    }
};
