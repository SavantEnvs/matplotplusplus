// Known-answer checks of matplot++'s public API (mayhem layer). Upstream ships no unit tests, so this
// program prints one "<name>: <value>" line per check; mayhem/test.sh diffs each line against
// mayhem/selftest.expected. It is built with the project's normal flags (no sanitizers).
#include <matplot/matplot.h>

#include <cstdio>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

using namespace matplot;

struct capture_backend : backend::backend_interface {
    std::string out_, all;
    bool consumes_gnuplot_commands() override { return true; }
    void run_command(const std::string &c) override { all += c; all += '\n'; }
    void include_comment(const std::string &) override {}
    bool is_interactive() override { return false; }
    bool render_data() override { return true; }
    bool new_frame() override { return true; }
    const std::string &output() override { return out_; }
    const std::string &output_format() override { return out_; }
};

template <class V> static std::string join(const V &v) {
    std::ostringstream o;
    for (size_t i = 0; i < v.size(); ++i) o << (i ? "," : "") << v[i];
    return o.str();
}

static size_t count(const std::string &h, const std::string &n) {
    size_t c = 0;
    for (size_t p = h.find(n); p != std::string::npos; p = h.find(n, p + 1)) ++c;
    return c;
}

int main() {
    std::cout << "histcounts_edges: "
              << join(histcounts({1, 2, 2, 3, 3, 3}, std::vector<double>{0.5, 1.5, 2.5, 3.5}))
              << "\n";
    auto hc = histcounts({1, 2, 2, 3, 3, 3, 4, 4, 4, 4}, size_t(4));
    std::cout << "histcounts_nbins: " << join(hc.first) << " | " << join(hc.second) << "\n";
    auto hp = histcounts({1, 2, 2, 3}, std::vector<double>{0.5, 1.5, 2.5, 3.5},
                         histogram::normalization::probability);
    std::cout << "histcounts_prob: " << join(hp) << "\n";
    std::cout << "tokenize: " << join(tokenize("the cat, the dog. a cat", " ,.")) << "\n";
    auto wc = wordcount("the cat, the dog. a cat the", {"a"}, " ,.", 10);
    std::cout << "wordcount: " << join(wc.first) << " | " << join(wc.second) << "\n";
    std::cout << "linspace: " << join(linspace(0, 1, 5)) << "\n";
    std::cout << "to_array_red: " << join(to_array(std::string_view("red"))) << "\n";
    std::cout << "to_array_hex: " << join(to_array(std::string_view("#00ff00"))) << "\n";
    line_spec ls("r--o");
    std::cout << "line_spec_color: " << join(ls.color()) << "\n";
    std::cout << "line_spec_marker: " << int(ls.marker_style()) << "\n";
    std::cout << "line_spec_plot: " << ls.plot_string() << "\n";
    auto [X, Y] = meshgrid(linspace(-1, 1, 5), linspace(-1, 1, 5));
    auto Z = transform(X, Y, [](double x, double y) { return x * x + y * y; });
    auto cl = contourc(X, Y, Z, std::vector<double>{0.5});
    size_t pts = 0;
    for (auto &l : cl) pts += l.first.size();
    std::cout << "contourc_lines: " << cl.size() << " points " << pts << "\n";

    auto be = std::make_shared<capture_backend>();
    auto f = figure_no_backend(true);
    f->backend(be);
    auto ax = f->current_axes();
    ax->plot(std::vector<double>{1, 2, 3}, std::vector<double>{4, 5, 6}, "-o");
    ax->title("hello");
    f->draw();
    if (getenv("MPP_DUMP")) std::cerr << be->all;
    std::cout << "draw_has_title: " << (be->all.find("set title \"{/:Bold hello}\"") != std::string::npos) << "\n";
    std::cout << "draw_plot_cmds: " << count(be->all, "plot ") << "\n";
    std::cout << "draw_data: "
              << (be->all.find("2.0000000000  5.0000000000") != std::string::npos) << "\n";

    // imread of a 2x2 binary PGM
    const char *p = "selftest_img.pgm";
    FILE *fp = fopen(p, "wb");
    const unsigned char pix[] = {0, 64, 128, 255};
    fprintf(fp, "P5\n2 2\n255\n");
    fwrite(pix, 1, 4, fp);
    fclose(fp);
    auto img = imread(p);
    std::remove(p);
    std::cout << "imread_channels: " << img.size() << "\n";
    if (!img.empty()) {
        std::vector<int> px;
        for (auto &row : img[0])
            for (auto v : row) px.push_back(int(v));
        std::cout << "imread_pixels: " << join(px) << "\n";
    }
    return 0;
}
