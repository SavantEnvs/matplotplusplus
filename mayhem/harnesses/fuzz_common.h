// Shared helpers for the matplot++ libFuzzer harnesses (mayhem layer, not upstream code).
//
// Every harness builds plots through the public axes_type API and then calls figure_type::draw(),
// which is where the plot objects generate their gnuplot command/data text (plot_string(),
// data_string(), legend_string() ...). The figure is created with figure_no_backend() and given a
// discard backend that consumes gnuplot commands, so nothing is ever spawned.
//
// State kept across inputs on purpose: one figure (figures are registered globally, creating one per
// input would grow the registry forever). It is reset per input with ax->clear() / f->clear_axes()-like
// calls in reset_figure(), so each input's result depends only on that input.
#pragma once
#include <matplot/matplot.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <memory>
#include <string>
#include <vector>

namespace fuzz {

    // The harness input format starts with a shape byte, a kind/mode byte and the first length
    // fields; anything shorter does not describe a plot and is rejected (-1), not padded.
    constexpr size_t kMinInput = 8;

    struct null_backend : matplot::backend::backend_interface {
        std::string out_;
        bool consumes_gnuplot_commands() override { return true; }
        void run_command(const std::string &) override {}
        void include_comment(const std::string &) override {}
        bool is_interactive() override { return false; }
        bool render_data() override { return true; }
        bool new_frame() override { return true; }
        const std::string &output() override { return out_; }
        const std::string &output_format() override { return out_; }
        bool output(const std::string &) override { return true; }
        bool output(const std::string &, const std::string &) override {
            return true;
        }
    };

    inline matplot::figure_handle &the_figure() {
        static matplot::figure_handle f = [] {
            auto h = matplot::figure_no_backend(true);
            h->backend(std::make_shared<null_backend>());
            return h;
        }();
        return f;
    }

    // Fresh axes for this input: drop every axes the previous input created.
    inline matplot::axes_handle reset_figure() {
        auto &f = the_figure();
        f->children({});
        auto ax = f->add_axes();
        f->current_axes(ax);
        return ax;
    }

    // Input layout: byte 0 is a reserved format byte (kept so the seed layout is unchanged). Shapes
    // are always consistent, as the plotting API's contract requires of a caller: every vector after
    // the first has the first one's length (capped at that call's maximum) and every grid has the
    // first grid's dimensions. Values (NaN/inf included) and empty data stay fully fuzzed; only
    // mismatched shapes, which a real caller would never pass, are not generated.
    class reader {
      public:
        reader(const uint8_t *d, size_t n) : d_(d), n_(n) { (void)u8(); }
        bool empty() const { return pos_ >= n_; }
        size_t remaining() const { return n_ - pos_; }
        uint8_t u8() { return pos_ < n_ ? d_[pos_++] : 0; }
        uint16_t u16() { return uint16_t(u8() | (uint16_t(u8()) << 8)); }
        bool boolean() { return u8() & 1; }
        size_t range(size_t max_inclusive) {
            return max_inclusive == 0 ? 0 : u16() % (max_inclusive + 1);
        }
        // Any double, NaN/inf included, either raw 8 bytes or a small "nice" value.
        double dbl() {
            uint8_t tag = u8();
            if (tag & 0x80) {
                double v = 0;
                uint8_t b[8] = {0};
                for (auto &x : b) x = u8();
                std::memcpy(&v, b, sizeof v);
                return v;
            }
            return (double(int8_t(u8())) / 4.0) * ((tag & 0x7) + 1);
        }
        std::vector<double> vec(size_t max_len) {
            size_t len = range(max_len);
            if (vec_len_ == SIZE_MAX) vec_len_ = len;
            len = vec_len_ > max_len ? max_len : vec_len_;
            std::vector<double> v(len);
            for (auto &x : v) x = dbl();
            return v;
        }
        std::vector<std::vector<double>> grid(size_t max_rows, size_t max_cols) {
            size_t r = range(max_rows), c = range(max_cols);
            if (rows_ == SIZE_MAX) {
                rows_ = r;
                cols_ = c;
            }
            r = rows_ > max_rows ? max_rows : rows_;
            c = cols_ > max_cols ? max_cols : cols_;
            std::vector<std::vector<double>> g(r, std::vector<double>(c));
            for (auto &row : g)
                for (auto &x : row) x = dbl();
            return g;
        }
        std::string str(size_t max_len) {
            size_t len = range(max_len);
            std::string s;
            while (len-- && pos_ < n_) s.push_back(char(d_[pos_++]));
            return s;
        }
        // The rest of the input as a string.
        std::string rest() {
            std::string s(reinterpret_cast<const char *>(d_ + pos_), n_ - pos_);
            pos_ = n_;
            return s;
        }

      private:
        const uint8_t *d_;
        size_t n_;
        size_t pos_{0};
        size_t vec_len_{SIZE_MAX};
        size_t rows_{SIZE_MAX}, cols_{SIZE_MAX};
    };

    // Render: this is where every plot object's gnuplot strings are produced.
    inline void draw() { the_figure()->draw(); }

} // namespace fuzz
