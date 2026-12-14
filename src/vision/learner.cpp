#include "vision/learner.hpp"
#include "core/config.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <unistd.h>

#include <nlohmann/json.hpp>

namespace hss {

namespace {

std::size_t fnv_index(const std::string& s) {
    std::uint64_t h = 1469598103934665603ULL;
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    return static_cast<std::size_t>(h % BoxLearner::kDim);
}

double sigmoid(double z) {
    z = std::clamp(z, -30.0, 30.0);
    return 1.0 / (1.0 + std::exp(-z));
}

double size_bin(double area_frac) {
    // log2 buckets of screen fraction, 0..7
    double v = std::log2(std::max(1e-6, area_frac)) + 14.0;
    return std::clamp(std::floor(v / 2.0), 0.0, 7.0);
}

}  // namespace

BoxLearner::BoxLearner() : w_(kDim, 0.0), g_(kDim, 0.0) {
    // Start as the heuristic: p = sigmoid(4*(heur-0.5)) until real feedback arrives.
    w_[fnv_index("heur")] = 1.0;
}

std::filesystem::path BoxLearner::default_path() {
    return ConfigManager::resolve_state_dir() / "box_model.json";
}

void BoxLearner::reset() {
    *this = BoxLearner();
}

double BoxLearner::trust(int warmup) const {
    if (warmup <= 0) return 1.0;
    return std::clamp(static_cast<double>(samples_) / warmup, 0.0, 1.0);
}

std::vector<std::pair<std::size_t, double>> BoxLearner::encode(const BoxFeatures& f) {
    std::vector<std::pair<std::size_t, double>> x;
    x.reserve(48);
    auto add = [&](const std::string& name, double v = 1.0) { x.emplace_back(fnv_index(name), v); };

    const std::string sb = std::to_string(static_cast<int>(size_bin(f.area_frac)));
    const std::string ar = f.aspect > 3.0 ? "wide" : (f.aspect < 0.33 ? "tall" : "norm");
    const std::string cls = f.wm_class.empty() ? "none" : f.wm_class;
    const std::string rk = std::to_string(std::min(f.rank, 5));
    const std::string rt = std::to_string(std::min(f.rank_from_top, 3));

    add("heur", 4.0 * (f.heur - 0.5));
    add("bias");
    add("t=" + f.type);
    add("s=" + f.source);
    add("p=" + f.preset);
    add("p+t=" + f.preset + "|" + f.type);
    add("t+sz=" + f.type + "|" + sb);
    add("p+t+sz=" + f.preset + "|" + f.type + "|" + sb);
    add("t+ar=" + f.type + "|" + ar);
    add("c=" + cls);
    add("c+t=" + cls + "|" + f.type);
    add("c+t+sz=" + cls + "|" + f.type + "|" + sb);
    add("c+rk=" + cls + "|" + rk);
    add("rk=" + rk);
    add("rt=" + rt);
    add("t+rk=" + f.type + "|" + rk);
    add("sz+rk=" + sb + "|" + rk);
    add("pos=" + std::to_string(static_cast<int>(std::clamp(f.cx_frac, 0.0, 0.999) * 3)) + "," +
        std::to_string(static_cast<int>(std::clamp(f.cy_frac, 0.0, 0.999) * 3)) + "|" + f.type);
    if (f.floating) add("floating");
    if (f.is_layer) add("layer");
    if (f.is_client) add("client");

    add("logarea", std::log2(std::max(1e-6, f.area_frac)) / 14.0 + 1.0);
    add("extent", f.extent - 0.5);
    add("contrast", std::clamp(f.contrast / 32.0, 0.0, 1.5) - 0.5);
    add("edge", f.edge - 0.5);
    add("interior", f.interior - 0.5);
    add("child", std::clamp(f.child_ratio, 0.0, 6.0) / 3.0);
    add("parent", std::clamp(f.parent_ratio, 0.0, 6.0) / 3.0);
    add("t+child=" + f.type + "|" + (f.child_ratio > 1.5 ? "big" : (f.child_ratio > 0.0 ? "small" : "none")));
    add("cursor_edge", std::clamp(f.cursor_edge, 0.0, 1.0) - 0.25);
    return x;
}

double BoxLearner::predict(const BoxFeatures& f) const {
    double z = 0.0;
    for (const auto& [i, v] : encode(f)) z += w_[i] * v;
    return sigmoid(z);
}

void BoxLearner::train(const BoxFeatures& f, double label, double weight) {
    if (weight <= 0.0) return;
    const auto x = encode(f);
    double z = 0.0;
    for (const auto& [i, v] : x) z += w_[i] * v;
    const double err = (sigmoid(z) - label) * weight;
    for (const auto& [i, v] : x) {
        double grad = err * v + l2_ * w_[i];
        g_[i] += grad * grad;
        w_[i] -= lr_ * grad / (std::sqrt(g_[i]) + 1e-6);
        w_[i] = std::clamp(w_[i], -8.0, 8.0);
    }
    ++samples_;
}

bool BoxLearner::load(const std::filesystem::path& path) {
    std::error_code ec;
    if (path.empty() || !std::filesystem::is_regular_file(path, ec)) return false;
    std::ifstream f(path);
    if (!f) return false;
    try {
        auto j = nlohmann::json::parse(f);
        if (!j.is_object() || j.value("dim", 0) != static_cast<int>(kDim)) return false;
        auto w = j.at("w").get<std::vector<double>>();
        auto g = j.at("g").get<std::vector<double>>();
        if (w.size() != kDim || g.size() != kDim) return false;
        w_ = std::move(w);
        g_ = std::move(g);
        samples_ = j.value("samples", 0);
        return true;
    } catch (...) {
        return false;
    }
}

bool BoxLearner::save(const std::filesystem::path& path) const {
    if (path.empty()) return false;
    std::error_code ec;
    if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path(), ec);
    auto rd = [](double v) { return std::round(v * 1e5) / 1e5; };
    std::vector<double> w(w_), g(g_);
    for (auto& v : w) v = rd(v);
    for (auto& v : g) v = rd(v);
    nlohmann::json j = {{"version", 1}, {"dim", kDim}, {"samples", samples_}, {"w", w}, {"g", g}};
    std::filesystem::path tmp = path;
    tmp += ".tmp." + std::to_string(getpid());
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f << j.dump() << '\n';
        if (!f) return false;
    }
    std::filesystem::rename(tmp, path, ec);
    return !ec;
}

}  // namespace hss
