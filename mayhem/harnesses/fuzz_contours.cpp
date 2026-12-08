// contour/contourf over fuzzed X/Y/Z grids and levels, plus the free contourc() generator, rendered
// with draw(). Reaches axes_objects/contours.cpp (grid neighbour bounds, fix 0080efb2f0) and
// util/contourc.cpp (QuadContourGenerator).
#include "fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < fuzz::kMinInput) return -1;  // shorter than the harness's own header
    fuzz::reader r(data, size);
    auto ax = fuzz::reset_figure();
    try {
        uint8_t mode = r.u8();
        auto X = r.grid(24, 24);
        auto Y = r.grid(24, 24);
        auto Z = r.grid(24, 24);
        auto levels = r.vec(12);
        size_t n_levels = r.range(12);
        const std::string spec_s = r.str(8);
        std::string_view spec(spec_s);
        if (mode & 0x10) {
            if (levels.empty())
                (void)matplot::contourc(Z, n_levels);
            else
                (void)matplot::contourc(X, Y, Z, levels);
        }
        matplot::contours_handle c;
        if (mode & 1)
            c = levels.empty() ? ax->contourf(X, Y, Z, n_levels, spec)
                               : ax->contourf(X, Y, Z, levels, spec, n_levels);
        else
            c = levels.empty() ? ax->contour(X, Y, Z, n_levels, spec)
                               : ax->contour(X, Y, Z, levels, spec, n_levels);
        if (mode & 2) c->contour_text(true);
        fuzz::draw();
    } catch (const std::exception &) {
    }
    return 0;
}
