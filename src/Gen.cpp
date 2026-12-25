#include "Gen.hpp"
#include <cmath>
#include <random>
#include <algorithm>
#include <sstream>

namespace GasGen {

float speedUnitsPerSecond(int s) {
    switch (s) {
        case 0: return 251.16f; // 0.5x
        case 1: return 311.58f; // 1x
        case 2: return 387.42f; // 2x
        case 3: return 468.00f; // 3x
        default: return 576.00f; // 4x
    }
}

// How far a cube travels horizontally during a full jump, in blocks.
// GD physics: ~1.9 blocks of height, ~3.6 blocks of travel at 1x.
// We keep a safety margin so generated layouts are always beatable.
float jumpDistanceBlocks(int s, float gravityScale) {
    float base = 3.6f;
    float sp = speedUnitsPerSecond(s) / 311.58f;
    return std::max(2.5f, base * sp / std::max(0.5f, gravityScale));
}

static inline float snap(float v) { return std::round(v * 30.f) / 30.f; }

GenResult generate(const GenConfig& cfg) {
    GenResult out;
    std::mt19937 rng(cfg.seed ? cfg.seed : 1337u);
    auto rnd = [&](int a, int b) { return std::uniform_int_distribution<int>(a, b)(rng); };
    auto rndf = [&](float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); };

    const float ups = speedUnitsPerSecond(cfg.speed);
    const float blocksPerSec = ups / 30.f;

    // ---- work out exact target length in blocks ----
    int targetBlocks = cfg.blocks;
    if (cfg.lengthMode == LengthMode::Seconds) {
        targetBlocks = std::max(20, (int)std::round(blocksPerSec * std::max(1.f, cfg.seconds)));
    } else if (cfg.lengthMode == LengthMode::Rows) {
        targetBlocks = std::max(20, cfg.segments * 6);
    }

    // difficulty 0..10 -> spacing and density
    const int diff = std::clamp(cfg.difficulty, 0, 10);
    const float jumpLen = jumpDistanceBlocks(cfg.speed);
    int gap = cfg.gapBlocks > 0 ? cfg.gapBlocks
                                : (int)std::round(jumpLen + 2.0f + (10 - diff) * 1.2f);
    gap = std::max(3, gap);
    const int clearance = std::max(cfg.minJumpClearance, (int)std::ceil(jumpLen));

    int yFloor = 0; // block rows
    auto addBlock = [&](int bx, int by) {
        GObj o{1, snap(bx * 30.f), snap(by * 30.f), 0.f, 1.f};
        out.objects.push_back(o);
    };
    auto addSpike = [&](int bx, int by) {
        GObj o{8, snap(bx * 30.f + 15.f), snap(by * 30.f), 0.f, 1.f};
        out.objects.push_back(o);
    };
    auto addDeco = [&](int bx, int by) {
        // safe, non-solid deco only: 1 small block is NOT safe, use 1763 (cloud) / 211 (coin) no.
        // We use tiny "pulse" squares from the 1.0 deco set (id 1344 = dot) - purely visual.
        if (!cfg.decorative || cfg.decoDensity <= 0) return;
        if (rnd(0, 99) > cfg.decoDensity) return;
        GObj o{1344, snap(bx * 30.f + rndf(0, 30)), snap(by * 30.f + rndf(20, 120)), 0.f, 0.6f};
        out.objects.push_back(o);
    };

    // ---- floor ----
    if (cfg.flatGround) {
        for (int bx = 0; bx <= targetBlocks + 10; ++bx) {
            addBlock(bx, -1);
            if (cfg.ceiling) addBlock(bx, std::max(cfg.maxHeight + 4, 8));
        }
    }

    // ---- runway ----
    int cursor = std::max(0, cfg.safeStart ? cfg.startRunway : 0);
    int endBlock = targetBlocks - (cfg.safeEnd ? cfg.endRunway : 0);
    int guard = 0;

    while (cursor < endBlock && out.objects.size() < (size_t)std::max(20, cfg.objectCount * 3) && guard++ < 5000) {
        int r = rnd(0, 99);
        int span = rnd(cfg.minPlatformWidth, std::max(cfg.minPlatformWidth, cfg.maxPlatformWidth));

        if (cfg.allowPlatforms && r < 35 && cfg.maxHeight > 0) {
            int h = rnd(1, cfg.maxHeight);
            for (int i = 0; i < span && cursor + i < endBlock; ++i) addBlock(cursor + i, h);
            addDeco(cursor, h + 1);
            cursor += span + gap;
        } else if (cfg.allowSpikes && r < 35 + (int)(cfg.spikeChance * 40)) {
            // single spike with guaranteed clearance afterwards
            addSpike(cursor, 0);
            cursor += std::max(clearance, cfg.noDoubleSpikes ? gap : clearance);
            addDeco(cursor - 1, 1);
        } else if (cfg.allowOrbs && r < 80) {
            // yellow orb (id 36) at jump height
            GObj o{36, snap(cursor * 30.f + 15.f), snap(2 * 30.f + 45.f), 0.f, 1.f};
            out.objects.push_back(o);
            cursor += gap;
        } else if (cfg.allowPads && r < 88) {
            GObj o{35, snap(cursor * 30.f + 15.f), snap(0.f), 0.f, 1.f};
            out.objects.push_back(o);
            cursor += gap;
        } else {
            // breathing room / decorative beat
            addDeco(cursor, 1);
            cursor += std::max(2, gap / 2);
        }

        // stop early if we hit the exact object target
        if (cfg.lengthMode == LengthMode::Objects && (int)out.objects.size() >= cfg.objectCount) break;
    }

    // trim to exact object count if requested
    if (cfg.lengthMode == LengthMode::Objects && (int)out.objects.size() > cfg.objectCount) {
        out.objects.resize(cfg.objectCount);
    }

    if (cfg.mirror) {
        float maxX = 0.f;
        for (auto& o : out.objects) maxX = std::max(maxX, o.x);
        for (auto& o : out.objects) o.x = maxX - o.x;
    }

    float maxX = 0.f;
    for (auto& o : out.objects) maxX = std::max(maxX, o.x);

    out.endX = maxX;
    out.blocksUsed = (int)std::round(maxX / 30.f);
    out.objectCount = (int)out.objects.size();
    out.lengthSeconds = (maxX / ups);

    std::ostringstream ss;
    ss << "Generated " << out.objectCount << " objects | "
       << out.blocksUsed << " blocks | "
       << out.lengthSeconds << " s at " << (cfg.speed == 0 ? 0.5f : (float)cfg.speed) << "x | seed " << cfg.seed;
    out.summary = ss.str();
    return out;
}

} // namespace GasGen
