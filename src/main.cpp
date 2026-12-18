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

// The ~ key (Windows virtual key 0xC0, the key left of 1 on US keyboards).
constexpr auto TILDE_KEY = static_cast<enumKeyCodes>(0xC0);

namespace {
    bool g_loaded = false;
    bool g_playing = false;
    size_t g_index = 0;
    int g_lastFrame = -1;
    MacroReplay g_replay;

    // The GDR result type differs between versions, so check it generically.
    template <typename R>
    bool resultOk(R const& r) {
        if constexpr (requires { r.isOk(); }) return r.isOk();
        else if constexpr (requires { r.has_value(); }) return r.has_value();
        else if constexpr (requires { static_cast<bool>(r); }) return static_cast<bool>(r);
        else return true;
    }

    // Loads the file chosen in the mod settings. Silent apart from the log.
    void loadMacro() {
        g_loaded = false;
        g_playing = false;

        auto path = Mod::get()->getSettingValue<std::filesystem::path>("macro-file");
        if (path.empty()) return;

        auto data = file::readBinary(path);
        if (!data) {
            log::warn("Tilde Macro: couldn't read {}", path.string());
            return;
        }

        auto res = MacroReplay::importData(data.unwrap());
        if (!resultOk(res)) {
            log::warn("Tilde Macro: invalid GDR2 file {}", path.string());
            return;
        }

        g_replay = std::move(res.unwrap());

        // GDR stores P1 inputs then P2 inputs, so sort by frame after loading.
        std::stable_sort(g_replay.inputs.begin(), g_replay.inputs.end(),
            [](auto const& a, auto const& b) { return a.frame < b.frame; });

        g_loaded = true;
        log::info("Tilde Macro: loaded {} inputs", g_replay.inputs.size());
    }
}

// Load at startup and reload whenever the setting changes.
$execute {
    loadMacro();
    listenForSettingChanges<std::filesystem::path>("macro-file", [](std::filesystem::path) {
        loadMacro();
    });
}

class $modify(TildeKeys, CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool repeat, double timestamp) {
        if (key == TILDE_KEY && down && !repeat) {
            auto pl = PlayLayer::get();
            if (pl && g_loaded) {
                if (g_playing) {
                    g_playing = false;
                } else {
                    g_playing = true;
                    g_index = 0;
                    g_lastFrame = -1;
                    pl->resetLevelFromStart();
                }
                return true;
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
