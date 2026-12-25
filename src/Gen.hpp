#pragma once
#include <vector>
#include <string>
#include <cstdint>

// One object to place in the editor, in GD units (1 block = 30 units).
struct GObj {
    int id;        // GD object ID: 1 = block, 8 = spike, 39 = platform, 35 = yellow pad, 36 = yellow orb
    float x;       // world X in units
    float y;       // world Y in units
    float rot;     // rotation in degrees
    float scale;   // scale
};

enum class LengthMode : int {
    Seconds = 0,      // exact time in seconds
    Objects = 1,      // exact object count
    Blocks  = 2,      // exact length in blocks
    Rows    = 3,      // exact number of "segments" (jump cycles)
};

struct GenConfig {
    uint32_t seed = 0;
    LengthMode lengthMode = LengthMode::Seconds;

    // Length controls (extremely specific)
    float seconds = 45.f;        // exact target time
    int   objectCount = 250;     // exact target object count (soft cap when other modes)
    int   blocks = 600;          // exact length in blocks
    int   segments = 40;         // exact jump cycles

    // Difficulty 0..10 (0 = auto/easy, 10 = extreme demon-ish but still possible)
    int difficulty = 4;

    // Gameplay
    int   speed = 1;             // 0 = 0.5x, 1 = 1x, 2 = 2x, 3 = 3x, 4 = 4x
    bool  allowSpikes = true;
    bool  allowPlatforms = true;
    bool  allowOrbs = false;
    bool  allowPads = false;
    float spikeChance = 0.35f;   // 0..1
    int   gapBlocks = 0;         // 0 = auto from difficulty
    int   maxHeight = 3;         // max platform height in blocks
    int   minPlatformWidth = 2;
    int   maxPlatformWidth = 5;
    bool  flatGround = true;     // block floor
    bool  ceiling = false;
    bool  decorative = true;     // add deco (pulses, coins? no - safe deco only)
    int   decoDensity = 30;      // 0..100
    bool  mirror = false;
    bool  safeStart = true;      // empty runway at start
    int   startRunway = 8;       // blocks of clear runway
    bool  safeEnd = true;        // clear finish
    int   endRunway = 6;
    bool  noDoubleSpikes = true; // never two spikes within jump distance
    int   minJumpClearance = 4;  // guaranteed clear blocks after every spike

    // Song
    bool  changeSong = false;
    int   songId = 0;
    bool  customSong = false;
    int   songOffset = 0;
};

struct GenResult {
    std::vector<GObj> objects;
    float endX = 0.f;      // last object X (units)
    float lengthSeconds = 0.f;
    int   blocksUsed = 0;
    int   objectCount = 0;
    std::string summary;
};

namespace GasGen {
    GenResult generate(const GenConfig& cfg);
    float speedUnitsPerSecond(int speedIndex);
    float jumpDistanceBlocks(int speedIndex, float gravityScale = 1.f);
}
