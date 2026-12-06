#include "kernel.h"
#include <cstdio>
#include <string>
#include <vector>
#include <random>
#include <algorithm>
#include <chrono>
#include <cstdlib>

using namespace nscad::kernel;

static std::string build_seed_json() {
    CadDatabase db;
    db.add_layer(CadLayer{"LINE", 0x00FF00FF, 0.35, "CONTINUOUS", true, false, false, true, 0.0});
    db.add_line({0.0, 0.0}, {10.0, 0.0}, "LINE");
    db.add_circle({5.0, 5.0}, 2.5, "LINE");
    db.add_arc({0.0, 0.0}, 3.0, 0.0, 1.57079632679, "LINE");

    CadBlock blk;
    blk.name = "OPEN";
    blk.base_point = {0.0, 0.0};
    CadEntity sub;
    sub.become(EntityType::Line);
    sub.layer = "LINE";
    sub.start_pt() = {0.0, 0.0};
    sub.end_pt() = {1.0, 0.0};
    blk.entities.push_back(sub);
    db.add_block(std::move(blk));
    db.add_insert("OPEN", {2.0, 2.0}, Point2D{1.0, 1.0}, 0.0, "LINE");

    return db.serialize();
}

int main(int argc, char** argv) {
    int max_iters = 50000;
    if (argc > 1) {
        max_iters = std::atoi(argv[1]);
        if (max_iters <= 0) max_iters = 50000;
    }

    std::string base_json = build_seed_json();
    std::mt19937 rng(12345);

    const std::vector<std::string> boundary_numbers = {
        "1e300", "-5", "1e400", "-1e400", "1e40", "-1e30",
        "1e20", "0", "-0", "0.00000000000000001", "99999999999999999999",
        "NaN", "Infinity", "-Infinity", "null", "true", "false", "[]", "{}"
    };

    const std::vector<std::string> target_keys = {
        "next_id", "id", "version", "format", "precision",
        "color_rgb", "lineweight", "visible", "locked",
        "start_pt", "end_pt", "center", "radius", "layers", "entities"
    };

    long accepted = 0;
    long rejected = 0;

    auto t0 = std::chrono::steady_clock::now();

    for (int t = 0; t < max_iters; ++t) {
        std::string mutated = base_json;
        std::uniform_int_distribution<int> mode_dist(0, 6);
        int mode = mode_dist(rng);

        switch (mode) {
            case 0: {
                // Mutate a target key value with boundary numbers or types
                std::uniform_int_distribution<size_t> k_dist(0, target_keys.size() - 1);
                std::uniform_int_distribution<size_t> v_dist(0, boundary_numbers.size() - 1);
                const std::string& key = target_keys[k_dist(rng)];
                const std::string& val = boundary_numbers[v_dist(rng)];
                std::string needle = "\"" + key + "\":";
                size_t pos = mutated.find(needle);
                if (pos != std::string::npos) {
                    size_t comma = mutated.find_first_of(",}", pos + needle.size());
                    if (comma != std::string::npos) {
                        mutated.replace(pos + needle.size(), comma - (pos + needle.size()), " " + val);
                    }
                }
                break;
            }
            case 1: {
                // Single random character mutation / corruption
                if (!mutated.empty()) {
                    std::uniform_int_distribution<size_t> pos_dist(0, mutated.size() - 1);
                    std::uniform_int_distribution<int> char_dist(0, 255);
                    mutated[pos_dist(rng)] = static_cast<char>(char_dist(rng));
                }
                break;
            }
            case 2: {
                // Duplicate keys or duplicate tokens
                std::uniform_int_distribution<size_t> k_dist(0, target_keys.size() - 1);
                const std::string& key = target_keys[k_dist(rng)];
                std::string needle = "\"" + key + "\":";
                size_t pos = mutated.find(needle);
                if (pos != std::string::npos) {
                    mutated.insert(pos, needle + " 1, ");
                }
                break;
            }
            case 3: {
                // Random byte deletion
                if (mutated.size() > 10) {
                    std::uniform_int_distribution<size_t> pos_dist(0, mutated.size() - 10);
                    std::uniform_int_distribution<size_t> len_dist(1, 10);
                    mutated.erase(pos_dist(rng), len_dist(rng));
                }
                break;
            }
            case 4: {
                // Random truncation
                if (mutated.size() > 5) {
                    std::uniform_int_distribution<size_t> cut_dist(1, mutated.size() - 1);
                    mutated.resize(cut_dist(rng));
                }
                break;
            }
            case 5: {
                // Structural corruption (insert unbalanced braces/brackets)
                const char syntax_chars[] = {'{', '}', '[', ']', ':', ',', '\"', '\\'};
                std::uniform_int_distribution<size_t> pos_dist(0, mutated.size());
                std::uniform_int_distribution<size_t> char_dist(0, sizeof(syntax_chars) - 1);
                mutated.insert(pos_dist(rng), 1, syntax_chars[char_dist(rng)]);
                break;
            }
            case 6: {
                // Insert nested arrays/objects (depth bounded <= 40 to avoid stack exhaustion)
                std::uniform_int_distribution<int> depth_dist(5, 40);
                int d = depth_dist(rng);
                std::string deep;
                deep.reserve(static_cast<size_t>(d * 2));
                for (int i = 0; i < d; ++i) deep += '[';
                for (int i = 0; i < d; ++i) deep += ']';
                std::string ent_needle = "\"entities\":";
                size_t p = mutated.find(ent_needle);
                if (p != std::string::npos) {
                    mutated.replace(p + ent_needle.size(), 2, deep);
                }
                break;
            }
        }

        CadDatabase db;
        auto res = deserialize_database(db, mutated);
        if (res.ok) {
            ++accepted;
        } else {
            ++rejected;
        }
    }

    auto t1 = std::chrono::steady_clock::now();
    double secs = std::chrono::duration<double>(t1 - t0).count();

    std::printf("JSON FUZZ: iters=%d, accepted=%ld, rejected=%ld in %.2f seconds\n",
                max_iters, accepted, rejected, secs);
    std::printf("JSON FUZZ: 0 crashes or unhandled aborts.\n");

    return 0;
}
