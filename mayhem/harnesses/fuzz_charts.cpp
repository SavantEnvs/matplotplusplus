// The remaining chart families (bar/barstacked/boxplot/pie/quiver/quiver3/feather/compass/polarplot/
// geobubble) from same-length fuzzed vectors, rendered with draw(). Reaches
// axes_objects/bars.cpp, box_chart.cpp, vectors.cpp, circles.cpp and the polar/geo paths of axes_type.cpp.
#include "fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < fuzz::kMinInput) return -1;  // shorter than the harness's own header
    fuzz::reader r(data, size);
    auto ax = fuzz::reset_figure();
    try {
        uint8_t kind = r.u8();
        const std::string spec_s = r.str(8);
        std::string_view spec(spec_s);
        auto a = r.vec(48), b = r.vec(48), c = r.vec(48), d = r.vec(48), e = r.vec(48);
        switch (kind % 12) {
        case 0: ax->bar(a, b); break;
        case 1: ax->bar(std::vector<std::vector<double>>{a, b, c}); break;
        case 2: ax->barstacked(std::vector<std::vector<double>>{a, b, c}); break;
        case 3: ax->boxplot(a); break;
        case 4: {
            std::vector<std::string> groups(a.size());
            for (auto &g : groups) g = r.str(3);
            ax->boxplot(a, groups);
            break;
        }
        case 5: {
            std::vector<std::string> labels(a.size());
            for (auto &l : labels) l = r.str(6);
            ax->pie(a, b, labels);
            break;
        }
        case 6: ax->quiver(a, b, c, d, e, r.dbl(), spec); break;
        case 7: {
            auto Z = r.grid(8, 8), U = r.grid(8, 8), V = r.grid(8, 8), W = r.grid(8, 8);
            ax->quiver3(Z, U, V, W, r.dbl(), spec);
            break;
        }
        case 8: ax->feather(a, b, spec); break;
        case 9: ax->compass(a, b, spec); break;
        case 10: ax->polarplot(a, b, spec); break;
        case 11: ax->geobubble(a, b, c, d); break;
        }
        fuzz::draw();
    } catch (const std::exception &) {
    }
    return 0;
}
