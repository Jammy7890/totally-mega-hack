// Native sanity test for the generator. Does NOT need Geode or Geometry Dash.
//
//   g++ -std=c++20 -O1 -g -fsanitize=address,undefined
//       -I src tests/test_generator.cpp src/Generator.cpp src/Presets.cpp -o test_generator
//   ./test_generator            # prints stats for every preset
//   ./test_generator --dump     # also writes sample_<preset>.txt level strings

#include "Generator.hpp"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <regex>
#include <string>

using namespace autodeco;

static std::vector<LayoutObject> makeLayout() {
    std::vector<LayoutObject> v;
    auto block = [&](int cx, int cy) { v.push_back({cx * 30.f + 15.f, cy * 30.f + 15.f, Kind::Solid, true}); };
    auto hazard = [&](int cx, int cy) { v.push_back({cx * 30.f + 15.f, cy * 30.f + 15.f, Kind::Blocked, true}); };
    auto slab = [&](int cx, int cy) { v.push_back({cx * 30.f + 15.f, cy * 30.f + 7.f, Kind::Partial, true}); };

    for (int x = 0; x < 200; ++x) block(x, 0);                 // floor row
    for (int x = 20; x < 30; ++x) { block(x, 3); block(x, 4); } // floating platform
    for (int x = 60; x < 75; ++x) block(x, 6);                  // higher platform
    for (int y = 1; y < 8; ++y) block(100, y);                  // wall
    for (int x = 120; x < 140; ++x) { block(x, 7); block(x, 8); } // ceiling slab
    hazard(40, 1); hazard(41, 1); slab(50, 1);
    return v;
}

static bool wellFormed(std::string const& chunk) {
    // every object: k,v pairs of integers/decimals, terminated by ';'
    static std::regex const obj(R"(^(-?\d+(\.\d+)?,-?\d+(\.\d+)?)(,-?\d+(\.\d+)?,-?\d+(\.\d+)?)*;)");
    size_t pos = 0;
    while (pos < chunk.size()) {
        size_t end = chunk.find(';', pos);
        if (end == std::string::npos) return false;
        std::string one = chunk.substr(pos, end - pos + 1);
        if (!std::regex_match(one, obj)) {
            std::printf("  BAD OBJECT: %s\n", one.c_str());
            return false;
        }
        if (one.rfind("1,", 0) != 0) return false;  // key 1 (id) must come first
        pos = end + 1;
    }
    return true;
}

int main(int argc, char** argv) {
    bool dump = argc > 1 && std::strcmp(argv[1], "--dump") == 0;
    auto layout = makeLayout();
    int failures = 0;

    auto const& ps = presets();
    std::printf("%zu presets, layout of %zu objects\n\n", ps.size(), layout.size());

    for (size_t i = 0; i < ps.size(); ++i) {
        Options o;
        o.presetIndex = static_cast<int>(i);
        o.seed = 12345;
        o.sideDecor = true;
        // This test checks palette-trigger serialization explicitly; the new
        // default keeps Theme Colors off to preserve existing level channels.
        o.colors = true;
        o.recolorLayout = true;
        auto a = generate(layout, o);
        auto b = generate(layout, o);   // determinism check

        bool ok = a.error.empty() && a.chunks == b.chunks;
        for (auto const& c : a.chunks) ok = ok && wellFormed(c);
        if (a.objectCount <= 0) ok = false;
        // triggers: 12 with recolor on
        if (a.triggerCount != 12) { std::printf("  unexpected trigger count %d\n", a.triggerCount); ok = false; }
        if (a.chunks.empty() || a.chunks.back().find("nan") != std::string::npos ||
            a.chunks.back().find("inf") != std::string::npos) ok = false;

        std::printf("%-16s objects=%-5d triggers=%-3d chunks=%zu capped=%d  %s\n", ps[i].name.c_str(),
                    a.objectCount, a.triggerCount, a.chunks.size(), a.capped ? 1 : 0, ok ? "OK" : "FAIL");
        if (!ok) ++failures;

        if (dump) {
            std::ofstream f("sample_" + std::to_string(i) + ".txt");
            for (auto const& c : a.chunks) f << c;
        }
    }

    // different seeds must differ
    Options o1, o2;
    o1.seed = 1; o2.seed = 2;
    if (generate(layout, o1).chunks == generate(layout, o2).chunks) { std::printf("seed has no effect!\n"); ++failures; }

    // empty layout -> error, not a crash
    if (generate({}, Options{}).error.empty()) { std::printf("empty layout should error\n"); ++failures; }

    // selected-only with nothing selected -> error
    {
        auto copy = layout;
        for (auto& l : copy) l.selected = false;
        if (generate(copy, Options{}).error.empty()) { std::printf("nothing selected should error\n"); ++failures; }
    }

    // object cap is honoured
    {
        Options o;
        o.maxObjects = 150;
        o.presetIndex = 0;
        auto r = generate(layout, o);
        if (!r.capped || r.objectCount > 150) { std::printf("cap not honoured: %d\n", r.objectCount); ++failures; }
    }

    // Every normal block must receive an on-block motif, with background
    // and every other decoration pass disabled.
    {
        Options o;
        o.outlines = false;
        o.glow = false;
        o.blockDetails = true;
        o.topDecor = false;
        o.groundDecor = false;
        o.hangDecor = false;
        o.sideDecor = false;
        o.props = false;
        o.background = false;
        o.colors = false;

        auto r = generate(layout, o);
        if (!r.error.empty() || r.blockDetailCount != r.sourceCount ||
            r.objectCount < r.sourceCount) {
            std::printf("not every normal block received a detail: %d / %d\n",
                        r.blockDetailCount, r.sourceCount);
            ++failures;
        }

        bool hasRealSurfaceMotif = false;
        for (auto const& chunk : r.chunks) {
            if (chunk.find("1,1820,") != std::string::npos)
                hasRealSurfaceMotif = true;
        }
        if (!hasRealSurfaceMotif) {
            std::printf("block details did not use a native block-design skin\\n");
            ++failures;
        }

        // A decoration already present in the level is left out of the source
        // block count; it is not converted, replaced, or deleted by generation.
        auto withExistingDeco = layout;
        withExistingDeco.push_back({15.f, 15.f, Kind::Decoration, false});
        auto withDeco = generate(withExistingDeco, o);
        if (withDeco.error.size() || withDeco.blockDetailCount != withDeco.sourceCount ||
            withDeco.sourceCount != r.sourceCount) {
            std::printf("existing decoration incorrectly changed block selection\n");
            ++failures;
        }
    }

    // Block skins must preserve the source position rather than snapping to
    // an inferred x/y + 15 cell center.
    {
        std::vector<LayoutObject> one = {{12.5f, 42.25f, Kind::Solid, true}};
        Options o;
        o.outlines = false; o.glow = false; o.topDecor = false;
        o.groundDecor = false; o.hangDecor = false; o.sideDecor = false;
        o.props = false; o.background = false; o.colors = false;
        auto r = generate(one, o);
        bool exactPosition = false;
        for (auto const& chunk : r.chunks) {
            if (chunk.find("1,1820,2,12.50,3,42.25") != std::string::npos)
                exactPosition = true;
        }
        if (!r.error.empty() || !exactPosition) {
            std::printf("block skin was not placed at the source object's exact coordinates\\n");
            ++failures;
        }
    }

    if (presets().size() < 30) { std::printf("theme library too small: %zu\\n", presets().size()); ++failures; }

    // Theme Colors off must not reference uninitialized custom channels 981-986.
    {
        Options o;
        o.colors = false;
        auto r = generate(layout, o);
        bool hasUninitializedChannel = false;
        for (auto const& chunk : r.chunks) {
            for (int channel = 981; channel <= 986; ++channel) {
                const std::string main = ",21," + std::to_string(channel);
                const std::string detail = ",22," + std::to_string(channel);
                if (chunk.find(main) != std::string::npos ||
                    chunk.find(detail) != std::string::npos) {
                    hasUninitializedChannel = true;
                }
            }
        }
        if (hasUninitializedChannel || r.triggerCount != 0) {
            std::printf("Theme Colors off still referenced custom channels\\n");
            ++failures;
        }
    }

    // Top accents should be occasional, not forced onto almost every exposed edge.
    {
        Options o;
        o.blockDetails = false;
        o.outlines = false;
        o.glow = false;
        o.topDecor = true;
        o.groundDecor = false;
        o.hangDecor = false;
        o.sideDecor = false;
        o.props = false;
        o.background = false;
        o.colors = false;
        o.seed = 12345;
        auto r = generate(layout, o);
        if (r.error.size() || r.objectCount >= static_cast<int>(r.sourceCount * 0.5f)) {
            std::printf("top decoration is still too dense: %d / %d\\n",
                        r.objectCount, r.sourceCount);
            ++failures;
        }
    }

    // Ground decoration should appear below the lowest exposed floor row.
    {
        Options o;
        o.outlines = false;
        o.glow = false;
        o.topDecor = false;
        o.groundDecor = true;
        o.hangDecor = false;
        o.sideDecor = false;
        o.props = false;
        o.background = false;
        o.colors = false;
        auto r = generate(layout, o);
        bool belowFloor = false;
        for (auto const& chunk : r.chunks) {
            if (chunk.find(",3,-") != std::string::npos) belowFloor = true;
        }
        if (r.error.size() || !belowFloor) {
            std::printf("ground decoration should be placed below the lowest row\n");
            ++failures;
        }
    }

    // editor layer + colour option variants
    {
        Options o;
        o.editorLayer = 7;
        o.colors = false;
        auto r = generate(layout, o);
        bool hasLayer = !r.chunks.empty() && r.chunks[0].find(",20,7;") != std::string::npos;
        if (!hasLayer || r.triggerCount != 0) { std::printf("editor layer/colors option failed\n"); ++failures; }
    }

    std::printf("\n%s\n", failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    return failures ? 1 : 0;
}
