#pragma once

#include "ppsspp_api.hpp"
#include <vector>
#include <string>

namespace bp {

enum class BreakpointCondition {
    ExecOffset,
    File,
    InsSignature,
    InsClass,
    Block,
    Status,
    Flag,
    IntLocal,
    IntGlobal,
    FloatLocal,
    FloatGlobal,
    FlowId, // should be useful for stepping over or out
};

enum class CompType {
    Equal,
    NotEqual,
    Less,
    Greater,
    LessEqual,
    GreaterEqual,
};

struct BreakpointCheck {
    BreakpointCondition condition;
    CompType comparison = CompType::Equal;

    u32 arg1;
    u32 arg2;
    float farg1;
    float farg2;
    std::string_view sarg1;

private:
    template <typename T, typename U>
    constexpr bool DoCheck(const T &first, const U &second) const {
        switch (comparison) {
            case CompType::Equal: {
                return first == second;
            }
            case CompType::NotEqual: {
                return first != second;
            }
            case CompType::Less: {
                return first < second;
            }
            case CompType::Greater: {
                return first > second;
            }
            case CompType::LessEqual: {
                return first <= second;
            }
            case CompType::GreaterEqual: {
                return first >= second;
            }

            default: {
                // report error?
                return false;
            }
        }
    }

public:
    bool Satisfied(const PacState &state, const MIPSState &mips) const;

    static BreakpointCheck ExecOffset(u32 offset, u32 callstack_pos = 0) {
        return {.condition = BreakpointCondition::ExecOffset, .arg1 = callstack_pos, .arg2 = offset};
    }
    static BreakpointCheck File(std::string_view name) {
        return {.condition = BreakpointCondition::File, .sarg1 = name};
    }
    static BreakpointCheck InsSignature(u32 signature, u32 callstack_pos = 0) {
        return {.condition = BreakpointCondition::InsSignature, .arg1 = callstack_pos, .arg2 = signature};
    }
    static BreakpointCheck InsClass(u32 class_id, u32 callstack_pos = 0) {
        return {.condition = BreakpointCondition::InsClass, .arg1 = callstack_pos, .arg2 = class_id};
    }
    static BreakpointCheck BlockId(u32 blk) { return {.condition = BreakpointCondition::Block, .arg1 = blk}; }
    static BreakpointCheck Status(u32 status) { return {.condition = BreakpointCondition::Status, .arg1 = status}; }
    static BreakpointCheck Flag(u32 flag_id, bool expected) {
        return {.condition = BreakpointCondition::Flag, .arg1 = flag_id, .arg2 = u32(expected)};
    }
    static BreakpointCheck IntLocal(u32 var_num, u32 expected) {
        return {.condition = BreakpointCondition::IntLocal, .arg1 = var_num, .arg2 = expected};
    }
    static BreakpointCheck IntGlobal(u32 var_num, u32 expected) {
        return {.condition = BreakpointCondition::IntGlobal, .arg1 = var_num, .arg2 = expected};
    }
    static BreakpointCheck FloatLocal(u32 var_num, float expected) {
        return {.condition = BreakpointCondition::FloatLocal, .arg1 = var_num, .farg1 = expected};
    }
    static BreakpointCheck FloatGlobal(u32 var_num, float expected) {
        return {.condition = BreakpointCondition::FloatGlobal, .arg1 = var_num, .farg1 = expected};
    }
};

enum BreakAction {
    None = 0,
    LogFormat = (1 << 0),
    LogAhead = (1 << 1),
    Halt = (1 << 2),
};

constexpr BreakAction &operator|=(BreakAction &lhs, const BreakAction &rhs) {
    lhs = BreakAction(lhs | rhs);
    return lhs;
}

constexpr BreakAction operator|(const BreakAction &lhs, const BreakAction &rhs) {
    return BreakAction((u32)lhs | (u32)rhs);
}
constexpr BreakAction &operator&=(BreakAction &lhs, const BreakAction &rhs) {
    lhs = BreakAction(lhs & rhs);
    return lhs;
}

constexpr BreakAction operator&(const BreakAction &lhs, const BreakAction &rhs) {
    return BreakAction((u32)lhs & (u32)rhs);
}

struct Breakpoint {
    std::vector<BreakpointCheck> checks;
    BreakAction action = BreakAction::Halt;

    u32 log_ahead_count = 0;
    bool force_log_same_flow = false;
    std::string immediate_log_line;

    bool Satisfied(const PacState &state, const MIPSState &mips) const;
};

class BreakpointManager {
private:
    std::vector<Breakpoint> breakpoints_;
    u32 log_ahead_count_;
    u32 this_flow_log_ahead_count_;

    std::vector<std::string> immediate_log_lines_;

public:
    void addBreeakpoint(Breakpoint bp) { breakpoints_.push_back(std::move(bp)); }
    u32 getLogAheadCount() const { return log_ahead_count_; }
    u32 getThisFlowLogAheadCount() const { return this_flow_log_ahead_count_; }
    std::vector<std::string> takeImmediateLogLines() { return std::move(immediate_log_lines_); }

    BreakAction Exec(const PacState &state, const MIPSState &mips);
};

} // namespace bp