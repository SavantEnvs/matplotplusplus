// histcounts / histcounts2 and hist / binscatter / polarhistogram with every binning algorithm and
// normalization, rendered with draw(). Reaches axes_objects/histogram.cpp and freestanding/histcounts.cpp.
#include <algorithm>
#include <cmath>

#include "fuzz_common.h"

using matplot::histogram;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < fuzz::kMinInput) return -1;  // shorter than the harness's own header
    fuzz::reader r(data, size);
    auto ax = fuzz::reset_figure();
    try {
        uint8_t kind = r.u8();
        auto alg = histogram::binning_algorithm(r.u8() % 6);
        auto norm = static_cast<enum histogram::normalization>(r.u8() % 6);
        size_t nbins = r.range(64);
        auto d = r.vec(128);
        // Explicit bin edges have their own length (not the data's) and are sorted, because
        // histcounts(data, edges) takes monotonically increasing edges. NaN edges are kept and
        // ordered last, so the sort uses a strict weak order.
        std::vector<double> edges(r.range(16));
        for (auto &e : edges) e = r.dbl();
        std::sort(edges.begin(), edges.end(), [](double a, double b) {
            if (std::isnan(a)) return false;
            if (std::isnan(b)) return true;
            return a < b;
        });
        switch (kind % 6) {
        case 0:
            (void)matplot::histcounts(d, alg, norm);
            ax->hist(d, alg, norm);
            break;
        case 1:
            (void)matplot::histcounts(d, nbins, norm);
            ax->hist(d, nbins);
            break;
        case 2: {
            (void)matplot::histcounts(d, edges, norm);
            auto h = ax->hist(d, edges);
            h->normalization(norm);
            h->edge_color(r.str(10));
            break;
        }
        case 3: {
            auto y = r.vec(128);
            ax->binscatter(d, y, alg);
            break;
        }
        case 4:
            ax->polarhistogram(d, nbins);
            break;
        case 5: {
            auto y = r.vec(128);
            ax->binscatter(d, y, nbins, r.range(64),
                          matplot::bin_scatter_style(r.u8() % 5), norm);
            break;
        }
        }
        fuzz::draw();
    } catch (const std::exception &) {
    }
    return 0;
}
