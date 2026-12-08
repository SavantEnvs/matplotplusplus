// Line-family plots (plot/plot3/stairs/stem/scatter/area/errorbar) + line::marker_indices, rendered
// with figure_type::draw(). Reaches axes_objects/line.cpp (marker index bounds, fix 0080efb2f0),
// stair.cpp, error_bar.cpp, filled_area.cpp, core/line_spec.cpp.
#include <algorithm>
#include "fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < fuzz::kMinInput) return -1;  // shorter than the harness's own header
    fuzz::reader r(data, size);
    auto ax = fuzz::reset_figure();
    try {
        int n_plots = 1 + r.range(2);
        ax->hold(true);
        for (int p = 0; p < n_plots && !r.empty(); ++p) {
            uint8_t kind = r.u8() % 8;
            const std::string spec_s = r.str(12);
            std::string_view spec(spec_s);
            auto x = r.vec(64);
            auto y = r.vec(64);
            switch (kind) {
            case 0:
            case 1: {
                auto l = kind == 0 ? ax->plot(x, y, spec) : ax->plot(y, spec);
                // At most one marker index per data point, each a valid index into the data.
                std::vector<size_t> idx(std::min<size_t>(r.range(16), y.size()));
                for (auto &i : idx) i = r.u16() % y.size();
                if (!idx.empty()) l->marker_indices(idx);
                if (r.boolean()) l->marker_face(r.boolean());
                if (r.boolean()) l->marker_size(float(r.u8()));
                break;
            }
            case 2: {
                auto z = r.vec(64);
                auto l = ax->plot3(x, y, z, spec);
                // At most one marker index per data point, each a valid index into the data.
                std::vector<size_t> idx(std::min<size_t>(r.range(16), y.size()));
                for (auto &i : idx) i = r.u16() % y.size();
                if (!idx.empty()) l->marker_indices(idx);
                break;
            }
            case 3:
                ax->stairs(x, y, spec);
                break;
            case 4:
                ax->stem(x, y, spec);
                break;
            case 5: {
                auto s = r.vec(64);
                auto c = r.vec(64);
                ax->scatter(x, y, s, c);
                break;
            }
            case 6:
                ax->area(x, y, r.dbl(), r.boolean(), spec);
                break;
            case 7: {
                auto yn = r.vec(64), yp = r.vec(64), xn = r.vec(64), xp = r.vec(64);
                ax->errorbar(x, y, yn, yp, xn, xp, spec);
                break;
            }
            }
        }
        fuzz::draw();
    } catch (const std::exception &) {
    }
    return 0;
}
