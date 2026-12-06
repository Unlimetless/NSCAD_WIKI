// Shared test fixtures for PHASE C split (test_security / test_correctness /
// test_api).  Replaces the inline anonymous-namespace helpers that used to
// live in test_audit_fixes.cpp.
#ifndef NSCAD_TEST_HELPERS_H
#define NSCAD_TEST_HELPERS_H

#include "kernel.h"
#include <string>

namespace nscad_test_helpers {

using nscad::kernel::CadBlock;
using nscad::kernel::CadDatabase;
using nscad::kernel::CadEntity;
using EntityType = nscad::kernel::EntityType;

inline CadBlock make_line_block(const std::string& name) {
    CadBlock blk;
    blk.name = name;
    CadEntity line;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {10.0, 0.0};
    blk.entities.push_back(line);
    return blk;
}

// One level of the "bomb": [line, fanout x INSERT(next)], or [line] when
// next is empty - the exponential-blowup vehicle from audit T1/T10.
inline CadBlock make_bomb_block(const std::string& name, int fanout, const std::string& next) {
    CadBlock blk;
    blk.name = name;
    CadEntity line;
    line.become(EntityType::Line);
    line.start_pt() = {0.0, 0.0};
    line.end_pt() = {1.0, 0.0};
    blk.entities.push_back(line);
    for (int i = 0; !next.empty() && i < fanout; ++i) {
        CadEntity ins;
        ins.become(EntityType::Insert);
        ins.block_name() = next;
        ins.insert_pt() = {static_cast<double>(i), 0.0};
        ins.scale() = {1.0, 1.0};
        blk.entities.push_back(ins);
    }
    return blk;
}

// The bomb as a DAG (a self insert is a cycle): levels blocks
// name, name_1, .., innermost first; 17 are the depths 0..16 it reached.
inline bool add_bomb_blocks(CadDatabase& db, const std::string& name, int fanout, int levels = 17) {
    for (int k = levels - 1; k >= 0; --k) {
        const std::string next = k + 1 < levels ? name + "_" + std::to_string(k + 1) : "";
        if (!db.add_block(make_bomb_block(k == 0 ? name : name + "_" + std::to_string(k), fanout, next))) {
            return false;
        }
    }
    return true;
}

} // namespace nscad_test_helpers

#endif // NSCAD_TEST_HELPERS_H
