// The style-string parsers: line_spec(std::string_view) + plot_string(), to_array(std::string_view)
// and string_to_color(). Reaches core/line_spec.cpp and util/colors.cpp.
#include "fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    std::string s(reinterpret_cast<const char *>(data), size);
    try {
        matplot::line_spec ls(s);
        for (int i = 0; i < 4; ++i)
            (void)ls.plot_string(matplot::line_spec::style_to_plot(i), true);
        (void)ls.color();
        (void)ls.marker_style();
    } catch (const std::exception &) {
    }
    try {
        (void)matplot::to_array(std::string_view(s));
    } catch (const std::exception &) {
    }
    try {
        (void)matplot::string_to_color(s);
    } catch (const std::exception &) {
    }
    return 0;
}
