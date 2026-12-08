// graph/digraph over a fuzzed edge list (node indices, one weight and label per edge, one label per
// node) with every layout algorithm, rendered with draw(). Reaches axes_objects/network.cpp and
// the bundled nodesoup layouts (fruchterman_reingold, kamada_kawai).
#include <algorithm>
#include "fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < fuzz::kMinInput) return -1;  // shorter than the harness's own header
    fuzz::reader r(data, size);
    auto ax = fuzz::reset_figure();
    try {
        uint8_t mode = r.u8();
        std::vector<std::pair<size_t, size_t>> edges(r.range(48));
        // Node indices are capped at 16 (a size cap, like every harness's): graph() always runs the
        // automatic layout, which is nodesoup's kamada_kawai below 100 nodes, and its cost grows
        // steeply with the node count (40 nodes: ~2 execs/s; 16 nodes: ~50).
        for (auto &e : edges) e = {r.u8() % 16, r.u8() % 16};
        // One weight per edge (or none), and the vertex count derived from the edges (0), so every
        // edge index is a valid node.
        std::vector<double> weights(r.boolean() ? edges.size() : 0);
        for (auto &w : weights) w = r.dbl();
        size_t n_vertices = 0;
        size_t max_node = 0;
        for (auto &e : edges) max_node = std::max({max_node, e.first + 1, e.second + 1});
        const std::string spec_s = r.str(6);
        std::string_view spec(spec_s);
        auto g = (mode & 1) ? ax->digraph(edges, weights, n_vertices, spec)
                            : ax->graph(edges, weights, n_vertices, spec);
        g->layout_algorithm(matplot::network::layout(r.u8() % 5));
        if (mode & 2) {
            std::vector<std::string> nl(max_node);
            for (auto &s : nl) s = r.str(6);
            g->node_labels(nl);
        }
        if (mode & 4) {
            std::vector<std::string> el(edges.size());
            for (auto &s : el) s = r.str(6);
            g->edge_labels(el);
        }
        // The iteration count is an ordinary public setter; unset, the force layout always runs the
        // default 300 fruchterman_reingold iterations.
        g->layout_iterations(int(r.range(20)));
        fuzz::draw();
    } catch (const std::exception &) {
    }
    return 0;
}
