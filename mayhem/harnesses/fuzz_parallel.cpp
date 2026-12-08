// parallelplot over a rectangular fuzzed matrix (+ optional colors / line spec), rendered with draw().
// Reaches axes_objects/parallel_lines.cpp (tick loop bound, fix 0080efb2f0) and calcticks.
#include "fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < fuzz::kMinInput) return -1;  // shorter than the harness's own header
    fuzz::reader r(data, size);
    auto ax = fuzz::reset_figure();
    try {
        uint8_t mode = r.u8();
        std::vector<std::vector<double>> X(r.range(8));
        for (auto &row : X) row = r.vec(32);
        const std::string spec_s = r.str(8);
        std::string_view spec(spec_s);
        matplot::parallel_lines_handle p;
        if (mode & 1) {
            auto colors = r.vec(32);
            p = ax->parallelplot(X, colors, spec);
        } else {
            p = ax->parallelplot(X, spec);
        }
        p->jitter(mode & 2);
        fuzz::draw();
    } catch (const std::exception &) {
    }
    return 0;
}
