// 3-D surfaces and matrix images (surf/mesh/meshc/surfc/waterfall/ribbon/fence, heatmap/pcolor/
// image/imshow of channels) over same-shape fuzzed grids (any values), rendered with draw(). Reaches
// axes_objects/surface.cpp, matrix.cpp and the 3-D / colorbar paths of axes_type.cpp.
#include <algorithm>
#include "fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < fuzz::kMinInput) return -1;  // shorter than the harness's own header
    fuzz::reader r(data, size);
    auto ax = fuzz::reset_figure();
    try {
        uint8_t kind = r.u8();
        auto X = r.grid(16, 16);
        auto Y = r.grid(16, 16);
        auto Z = r.grid(16, 16);
        auto C = r.grid(16, 16);
        switch (kind % 12) {
        case 0: ax->surf(X, Y, Z, C, r.str(8)); break;
        case 1: ax->mesh(X, Y, Z, C); break;
        case 2: ax->meshc(X, Y, Z, C); break;
        case 3: ax->surfc(X, Y, Z, C); break;
        case 4: ax->waterfall(X, Y, Z, C); break;
        case 5: ax->ribbon(X, Y, Z, C, r.dbl()); break;
        case 6:
            // fence(X, Y, Z, c) uses c as a one-row colour grid, so it only matches a one-row Z.
            ax->fence(X, Y, Z, Z.size() == 1 ? C[0] : std::vector<double>{});
            break;
        case 7: ax->heatmap(Z); break;
        case 8: ax->pcolor(Z); break;
        case 9: ax->image(Z, r.boolean()); break;
        case 10: ax->image(X, Y, Z); break;
        case 11: {
            auto u8 = [](const std::vector<std::vector<double>> &g) {
                std::vector<std::vector<unsigned char>> o(g.size());
                for (size_t i = 0; i < g.size(); ++i)
                    for (double v : g[i])
                        o[i].push_back(std::isfinite(v) ? (unsigned char)std::clamp(v, 0.0, 255.0) : 0);
                return o;
            };
            ax->imshow(u8(X), u8(Y), u8(Z));
            break;
        }
        }
        if (kind & 0x20) ax->view(float(r.u8()), float(r.u8()));
        fuzz::draw();
    } catch (const std::exception &) {
    }
    return 0;
}
