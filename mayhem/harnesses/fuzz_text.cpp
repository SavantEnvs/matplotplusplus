// Text paths: wordcloud(text, black_list, delimiters) via tokenize/wordcount, text annotations,
// title/xlabel/legend/xticklabels strings, all rendered with draw() (escape() + label emission).
// Reaches util/common.cpp tokenize/wordcount/escape, axes_objects/labels.cpp, core/legend.cpp.
#include "fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < fuzz::kMinInput) return -1;  // shorter than the harness's own header
    fuzz::reader r(data, size);
    auto ax = fuzz::reset_figure();
    try {
        uint8_t mode = r.u8();
        std::string delims = r.str(8);
        std::vector<std::string> black(r.range(4));
        for (auto &b : black) b = r.str(8);
        std::string title = r.str(32);
        std::string label = r.str(32);
        std::string annot = r.str(32);
        std::string text = r.rest();
        ax->hold(true);
        if (mode & 1) {
            (void)matplot::wordcount(text, black, delims.empty() ? " ,.\n" : delims, 50);
            ax->wordcloud(text, black, delims.empty() ? " ,.\n" : delims, 50);
        } else {
            auto toks = matplot::tokenize(text, delims.empty() ? " ,.\n" : delims);
            if (toks.size() > 64) toks.resize(64);
            std::vector<double> xs, ys;
            for (size_t i = 0; i < toks.size(); ++i) {
                xs.push_back(double(i));
                ys.push_back(double(i % 7));
            }
            ax->plot(xs, ys);
            ax->xticklabels(toks);
            if (mode & 2) ax->legend(toks);
        }
        ax->text(0.5, 0.5, annot);
        ax->title(title);
        ax->xlabel(label);
        ax->ylabel(annot);
        fuzz::draw();
    } catch (const std::exception &) {
    }
    return 0;
}
