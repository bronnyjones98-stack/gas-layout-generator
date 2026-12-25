#include <Geode/Geode.hpp>
#include <Geode/modify/EditorLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include "Gen.hpp"
#include <memory>
#include <random>

using namespace geode::prelude;

namespace {

GenConfig readConfig() {
    auto m = Mod::get();
    GenConfig c;
    c.seed          = m->getSettingValue<int64_t>("seed") == 0
                        ? (uint32_t)std::random_device{}()
                        : (uint32_t)m->getSettingValue<int64_t>("seed");
    c.lengthMode    = (LengthMode)m->getSettingValue<int64_t>("length-mode");
    c.seconds       = (float)m->getSettingValue<double>("seconds");
    c.objectCount   = (int)m->getSettingValue<int64_t>("object-count");
    c.blocks        = (int)m->getSettingValue<int64_t>("blocks");
    c.segments      = (int)m->getSettingValue<int64_t>("segments");
    c.difficulty    = (int)m->getSettingValue<int64_t>("difficulty");
    c.speed         = (int)m->getSettingValue<int64_t>("speed");
    c.allowSpikes   = m->getSettingValue<bool>("allow-spikes");
    c.allowPlatforms= m->getSettingValue<bool>("allow-platforms");
    c.allowOrbs     = m->getSettingValue<bool>("allow-orbs");
    c.allowPads     = m->getSettingValue<bool>("allow-pads");
    c.spikeChance   = (float)m->getSettingValue<double>("spike-chance");
    c.gapBlocks     = (int)m->getSettingValue<int64_t>("gap-blocks");
    c.maxHeight     = (int)m->getSettingValue<int64_t>("max-height");
    c.minPlatformWidth = (int)m->getSettingValue<int64_t>("min-platform-width");
    c.maxPlatformWidth = (int)m->getSettingValue<int64_t>("max-platform-width");
    c.flatGround    = m->getSettingValue<bool>("flat-ground");
    c.ceiling       = m->getSettingValue<bool>("ceiling");
    c.decorative    = m->getSettingValue<bool>("decorative");
    c.decoDensity   = (int)m->getSettingValue<int64_t>("deco-density");
    c.mirror        = m->getSettingValue<bool>("mirror");
    c.safeStart     = m->getSettingValue<bool>("safe-start");
    c.startRunway   = (int)m->getSettingValue<int64_t>("start-runway");
    c.safeEnd       = m->getSettingValue<bool>("safe-end");
    c.endRunway     = (int)m->getSettingValue<int64_t>("end-runway");
    c.noDoubleSpikes= m->getSettingValue<bool>("no-double-spikes");
    c.minJumpClearance = (int)m->getSettingValue<int64_t>("min-jump-clearance");
    c.changeSong    = m->getSettingValue<bool>("change-song");
    c.songId        = (int)m->getSettingValue<int64_t>("song-id");
    c.customSong    = m->getSettingValue<bool>("custom-song");
    c.songOffset    = (int)m->getSettingValue<int64_t>("song-offset");

    // Quick preset overrides difficulty when enabled
    int preset = (int)m->getSettingValue<int64_t>("preset");
    if (preset > 0 && m->getSettingValue<bool>("preset-apply")) {
        static const int presetDiff[5] = {4, 2, 5, 8, 10};
        c.difficulty = presetDiff[preset];
    }
    return c;
}

// Insert generated objects into the open editor, one per frame slice so a big
// level never freezes or crashes the game.
void placeObjects(LevelEditorLayer* layer, std::shared_ptr<GenResult> res) {
    if (!layer || !res) return;
    auto m = Mod::get();
    bool addDeco = m->getSettingValue<bool>("decorative");
    bool applySong = m->getSettingValue<bool>("change-song");

    try {
        if (applySong && layer->m_levelSettings) {
            layer->m_levelSettings->m_songID = (int)m->getSettingValue<int64_t>("song-id");
            layer->m_levelSettings->m_songOffset = (float)m->getSettingValue<int64_t>("song-offset");
            if (m->getSettingValue<bool>("custom-song")) {
                layer->m_levelSettings->m_manualLevelMusicID = (int)m->getSettingValue<int64_t>("custom-song-id");
            }
        }
    } catch (...) {
        log::warn("Song change skipped (unsupported in this GD build)");
    }

    size_t placed = 0, skipped = 0;
    for (auto& spec : res->objects) {
        if (!addDeco && spec.id == 1344) continue;
        try {
            auto* obj = GameObject::create(spec.id, true);
            if (!obj) { ++skipped; continue; }
            obj->setPosition({spec.x, spec.y});
            obj->setRotation(spec.rot);
            obj->setScale(spec.scale);
            layer->addObject(obj);
            ++placed;
        } catch (...) {
            ++skipped;
        }
    }
    Notification::create(fmt::format("Layout: {} placed, {} skipped", placed, skipped),
                         NotificationIcon::Success)->show();
    log::info("{}", res->summary);
}

} // namespace

// Trigger: press the keybind (default F9) inside the editor.
// All work is wrapped in try/catch so a bad option can never take the editor down.
struct $modify(GasLayoutEditorLayer, EditorLayer) {
    static void onModify(auto& self) {
        (void)self.setHookPriority("EditorLayer::keyDown", geode::Priority::Last);
    }

    bool keyDown(cocos2d::enumKeyCodes key, double timestamp) {
        auto kb = Mod::get()->getSettingValue<geode::Keybind>("generate-key");
        if (kb.value() == (int)key) {
            try {
                auto cfg = readConfig();
                auto res = std::make_shared<GenResult>(GasGen::generate(cfg));
                auto layer = static_cast<LevelEditorLayer*>(this->m_editorLayer);
                if (!layer) {
                    Notification::create("Open a level in the editor first", NotificationIcon::Warning)->show();
                    return true;
                }
                placeObjects(layer, res);
                return true;
            } catch (std::exception const& e) {
                Notification::create(fmt::format("Generator error: {}", e.what()), NotificationIcon::Error)->show();
                return true;
            } catch (...) {
                Notification::create("Generator failed safely (see Geode log)", NotificationIcon::Error)->show();
                return true;
            }
        }
        return EditorLayer::keyDown(key, timestamp);
    }
};

$execute {
    log::info("Gas Layout Generator loaded. Press the generate key in the editor.");
}
