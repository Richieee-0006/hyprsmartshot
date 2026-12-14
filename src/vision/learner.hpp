#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace hss {

// Context-aware inputs describing one candidate box under the cursor.
struct BoxFeatures {
    std::string type = "detected";
    std::string source = "cv";
    std::string wm_class;
    std::string preset = "default";
    double area_frac = 0.0;      // box area / screen area
    double aspect = 1.0;         // w / h
    double cx_frac = 0.5;        // center x / screen w
    double cy_frac = 0.5;        // center y / screen h
    double extent = 1.0;
    double contrast = 30.0;
    double edge = 0.84;
    double interior = 0.82;
    double heur = 0.8;           // heuristic confidence 0..1
    bool floating = false;
    bool is_layer = false;
    bool is_client = false;
    int rank = 0;                // index from innermost box
    int rank_from_top = 0;       // index from outermost box
    double child_ratio = 0.0;    // ln(area / next-smaller area), 0 if none
    double parent_ratio = 0.0;   // ln(next-larger area / area), 0 if none
    double cursor_edge = 0.5;    // cursor distance to nearest box edge / min(w,h)
};

// Online logistic regression over hashed features (AdaGrad). Learns which nested box a
// user wants for a given app/preset/size/position context. Stored as a small JSON file.
class BoxLearner {
public:
    static constexpr std::size_t kDim = 512;

    BoxLearner();

    static std::filesystem::path default_path();
    bool load(const std::filesystem::path& path);
    bool save(const std::filesystem::path& path) const;

    double predict(const BoxFeatures& f) const;               // probability 0..1
    void train(const BoxFeatures& f, double label, double weight = 1.0);

    int samples() const { return samples_; }
    // 0 until enough data, then ramps to 1 — how much to trust the model over heuristics.
    double trust(int warmup = 30) const;
    void reset();

    static std::vector<std::pair<std::size_t, double>> encode(const BoxFeatures& f);

private:
    std::vector<double> w_;
    std::vector<double> g_;
    int samples_ = 0;
    double lr_ = 0.35;
    double l2_ = 1e-4;
};

}  // namespace hss
