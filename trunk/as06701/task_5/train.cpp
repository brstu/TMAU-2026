#include "nn.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <random>
#include <utility>
#include <vector>

namespace {

    constexpr size_t NUM_ROOMS  = 4;
    constexpr size_t NUM_TEMPS  = NUM_ROOMS + 1; // комнаты + улица

    constexpr double HEATER_MAX_TEMP     = 90.0;
    constexpr double ROOM_COUPLING       = 1.0 / 10.0;
    constexpr double OUTDOOR_COUPLING    = 1.0 / 50.0;
    constexpr double HEATER_COUPLING     = 1.0 / 15.0;
    constexpr double TARGET_TEMP_D       = 22.0;
    constexpr double REWARD_SCALE        = 0.05;

    constexpr int POP_SIZE               = 40;
    constexpr int ELITE_SIZE             = 8;
    constexpr int NUM_GENERATIONS        = 100;
    constexpr int STEPS_PER_EPISODE      = 30;

    constexpr float INIT_ROOM_MIN        = 15.0f;
    constexpr float INIT_ROOM_MAX        = 22.0f;
    constexpr float OUTDOOR_MIN          = 5.0f;
    constexpr float OUTDOOR_MAX          = 25.0f;

    constexpr float SIGMA_INIT           = 1.0f;
    constexpr float SIGMA_DECAY          = 0.97f;
    constexpr float OUT_BIAS_INIT        = -2.0f;

    constexpr float NORM_MEAN            = 0.0f;
    constexpr float NORM_STDDEV          = 1.0f;

} // namespace

struct Sim {
    std::array<double, NUM_TEMPS> temps{};
    std::array<double, NUM_ROOMS> powers{};

    Sim(float init_room, float outdoor) {
        for (size_t i = 0; i < NUM_ROOMS; ++i) temps[i] = init_room;
        temps[NUM_ROOMS] = outdoor;
        powers.fill(0.0);
    }

    void step() {
        std::array<double, NUM_TEMPS> old{};
        for (size_t i = 0; i < NUM_TEMPS; ++i) old[i] = temps[i];
        temps[NUM_ROOMS] = old[NUM_ROOMS];

        for (size_t i = 0; i < NUM_ROOMS; ++i) {
            double heater = old[i] + powers[i] * (HEATER_MAX_TEMP - old[i]);
            double delta = 0.0;
            for (size_t j = 0; j < NUM_ROOMS; ++j) {
                if (j == i) continue;
                delta += ROOM_COUPLING * (old[j] - old[i]);
            }
            delta += OUTDOOR_COUPLING * (old[NUM_ROOMS] - old[i]);
            delta += HEATER_COUPLING * (heater - old[i]);
            temps[i] = old[i] + delta;
        }
    }

    double step_reward() const {
        double r = 0.0;
        for (size_t i = 0; i < NUM_ROOMS; ++i) {
            double d = temps[i] - TARGET_TEMP_D;
            r += std::exp(-REWARD_SCALE * d * d);
        }
        return r / static_cast<double>(NUM_ROOMS);
    }
};

static double evaluate(const nn::Weights& w, int steps,
                       float init_room, float outdoor) {
    Sim sim(init_room, outdoor);
    double total = 0.0;
    for (int t = 0; t < steps; ++t) {
        std::array<float, NUM_TEMPS> temps{};
        for (size_t i = 0; i < NUM_TEMPS; ++i)
            temps[i] = static_cast<float>(sim.temps[i]);

        auto out = nn::predict(temps, w);
        for (size_t i = 0; i < NUM_ROOMS; ++i) sim.powers[i] = out[i];
        sim.step();
        total += sim.step_reward();
    }
    return total;
                       }

int main() {
    std::mt19937 rng(42);
    std::normal_distribution<float> norm(NORM_MEAN, NORM_STDDEV);
    std::uniform_real_distribution<float> init_dist(INIT_ROOM_MIN, INIT_ROOM_MAX);
    std::uniform_real_distribution<float> out_dist(OUTDOOR_MIN, OUTDOOR_MAX);

    nn::Weights mean;
    mean.fill(0.0f);

    constexpr size_t OUT_BIAS_OFF =
    nn::IN * nn::H1 + nn::H1 + nn::H1 * nn::H2 + nn::H2 + nn::H2 * nn::OUT;
    for (size_t i = 0; i < nn::OUT; ++i)
        mean[OUT_BIAS_OFF + i] = OUT_BIAS_INIT;

    float sigma = SIGMA_INIT;

    for (int gen = 0; gen < NUM_GENERATIONS; ++gen) {
        float init_room = init_dist(rng);
        float outdoor   = out_dist(rng);

        std::vector<std::pair<double, nn::Weights>> pop;
        pop.reserve(POP_SIZE);
        for (int k = 0; k < POP_SIZE; ++k) {
            nn::Weights w;
            for (size_t i = 0; i < nn::W_SIZE; ++i)
                w[i] = mean[i] + sigma * norm(rng);
            double r = evaluate(w, STEPS_PER_EPISODE, init_room, outdoor);
            pop.emplace_back(r, w);
        }
        std::sort(pop.begin(), pop.end(),
                    [](const auto& a, const auto& b) { return a.first > b.first; });

        nn::Weights nm;
        nm.fill(0.0f);
        for (int k = 0; k < ELITE_SIZE; ++k)
            for (size_t i = 0; i < nn::W_SIZE; ++i)
                nm[i] += pop[k].second[i] / static_cast<float>(ELITE_SIZE);

        mean = nm;
        sigma *= SIGMA_DECAY;

        if (gen % 5 == 0 || gen == NUM_GENERATIONS - 1) {
            double elite_avg = 0;
            for (int k = 0; k < ELITE_SIZE; ++k) elite_avg += pop[k].first;
                elite_avg /= static_cast<double>(ELITE_SIZE);
                std::printf("gen %3d | best=%.3f | elite_avg=%.3f | sigma=%.4f\n",
                gen, pop[0].first, elite_avg, sigma);
        }
    }

    {
        std::ofstream f("weights.bin", std::ios::binary);
            f.write(reinterpret_cast<const char*>(mean.data()), sizeof(mean));
    }

    {
        std::ofstream f("weights.hpp");
        f << "#pragma once\n// Auto-generated by train.cpp\n";
        f << "#include \"nn.hpp\"\n";
        f << "namespace nn {\n";
        f << "constexpr std::array<float, W_SIZE> WEIGHTS_RAW = {\n";
        for (size_t i = 0; i < nn::W_SIZE; ++i) {
            if (i % 8 == 0) f << "    ";
            f << mean[i] << "f";
            if (i + 1 < nn::W_SIZE) f << ",";
            if ((i + 1) % 8 == 0)  f << "\n";
            else if (i + 1 < nn::W_SIZE) f << " ";
        }
        f << "\n};\n} // namespace nn\n";
    }

    std::printf("Saved weights.bin and weights.hpp (%zu params)\n", nn::W_SIZE);
    std::printf("Sanity eval (init=18, outdoor=15): %.3f / %d\n",
            evaluate(mean, STEPS_PER_EPISODE, 18.0f, 15.0f),
            STEPS_PER_EPISODE);
    return 0;
}
