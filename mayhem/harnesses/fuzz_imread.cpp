// imread() of a fuzzed image file through the bundled CImg loaders, then imresize/rgb2gray and
// imshow(filename). The first byte picks one of CImg's built-in (in-process) formats; extensions that
// make CImg shell out to ImageMagick/GraphicsMagick/medcon are never used. The file goes to a
// per-process path under $TMPDIR.
#include "fuzz_common.h"

#include <cstdio>
#include <cstdlib>
#include <unistd.h>

static const char *const kExt[] = {"bmp", "pnm", "pgm", "ppm", "pfm", "cimg",
                                   "dlm", "asc", "hdr", "inr", "pan", "rgb",
                                   "rgba", "csv", "txt"};

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 1) return -1;
    const char *ext = kExt[data[0] % (sizeof kExt / sizeof kExt[0])];
    const char *tmp = getenv("TMPDIR");
    std::string path = std::string(tmp && *tmp ? tmp : "/tmp") + "/mpp_fuzz_" +
                       std::to_string(getpid()) + "." + ext;
    FILE *f = fopen(path.c_str(), "wb");
    if (!f) return 0;
    fwrite(data + 1, 1, size - 1, f);
    fclose(f);
    try {
        auto img = matplot::imread(path);
        if (!img.empty() && !img[0].empty() && img[0].size() * img[0][0].size() <= 4096) {
            if (img.size() == 3) (void)matplot::rgb2gray(img);
            (void)matplot::imresize(img, 0.5);
            auto ax = fuzz::reset_figure();
            ax->imshow(path);
            fuzz::draw();
        }
    } catch (const std::exception &) {
    }
    unlink(path.c_str());
    return 0;
}
