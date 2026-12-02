#include "breakpoints.hpp"
#include "pac_api.hpp"

#include <algorithm>

std::optional<u32> get_offset(const PacState &state, u32 callstack_pos) {
    u32 callstack_size = state.cur_block().callstack_size;
    if (callstack_pos < callstack_size) {
        return state.cur_block().get_callstack_item(callstack_size - 1 - callstack_pos).offset;
    }
    return std::nullopt;
}
std::optional<u32> get_signature(const PacState &state, u32 callstack_pos) {
    u32 callstack_size = state.cur_block().callstack_size;
    if (callstack_pos < callstack_size) {
        return state.cur_block().get_callstack_item(callstack_size - 1 - callstack_pos).instruction_signature;
    }
    return std::nullopt;
}
std::optional<u32> get_class_id(const PacState &state, u32 callstack_pos) {
    u32 callstack_size = state.cur_block().callstack_size;
    if (callstack_pos < callstack_size) {
        return state.cur_block().get_callstack_item(callstack_size - 1 - callstack_pos).get_class_id();
    }
    return std::nullopt;
}

namespace bp {
bool BreakpointCheck::Satisfied(const PacState &state, const MIPSState &mips) const {
    using enum BreakpointCondition;

    switch (condition) {
        case ExecOffset: {
            auto offset = get_offset(state, arg1);
            return DoCheck(offset, arg2);
        }
        case File: {
            return DoCheck(state.top().file_name, sarg1);
        }
        case InsSignature: {
            auto signature = get_signature(state, arg1);
            return DoCheck(signature, arg2);
        }
        case InsClass: {
            auto class_id = get_class_id(state, arg1);
            return DoCheck(class_id, arg2);
        }
        case Block: {
            return DoCheck(state.blk, arg1);
        }
        case Status: {
            return DoCheck(state.cur_block().status, arg1);
        }
        // TODO: invalid ids should just fail the check, with proper UI validation
        case Flag: {
            bool actual = pac::get_flag(state, arg1);
            bool expected = arg2 != 0;

            return actual == expected;
        }
        case IntLocal: {
            u32 value = pac::get_til(state, arg1);
            return DoCheck(value, arg2);
        }
        case IntGlobal: {
            u32 value = pac::get_tig(state, arg1);
            return DoCheck(value, arg2);
        }
        case FloatLocal: {
            float value = pac::get_tfl(state, arg1);
            return DoCheck(value, farg1);
        }
        case FloatGlobal: {
            float value = pac::get_tfg(state, arg1);
            return DoCheck(value, farg1);
        }
        case FlowId: {
            u64 flow_id = MakePacStateFlowId(state);
            u64 expected = ((u64)arg1 << 32) | arg2;
            return DoCheck(flow_id, expected);
        }

        default: {
            // report the error somehow
        }
    }

    return false;
}

bool Breakpoint::Satisfied(const PacState &state, const MIPSState &mips) const {
    bool result = std::all_of(checks.cbegin(), checks.cend(), [&state, &mips](const BreakpointCheck &check) {
        return check.Satisfied(state, mips);
    });

    return result;
}

BreakAction BreakpointManager::Exec(const PacState &state, const MIPSState &mips) {
    BreakAction result = BreakAction::None;
    u32 log_ahead_count = 0;
    u32 this_flow_log_ahead_count = 0;
    immediate_log_lines_.clear();

    for (const auto &bp : breakpoints_) {
        if (!bp.Satisfied(state, mips)) {
            continue;
        }
        if (bp.action & BreakAction::LogAhead) {
            if (bp.force_log_same_flow) {
                this_flow_log_ahead_count = std::max(this_flow_log_ahead_count, bp.log_ahead_count);
            } else {
                log_ahead_count = std::max(log_ahead_count, bp.log_ahead_count);
            }
        }
        if (bp.action & BreakAction::LogFormat) {
            immediate_log_lines_.push_back(bp.immediate_log_line);
        }
        result |= bp.action;
    }

    log_ahead_count_ = log_ahead_count;
    this_flow_log_ahead_count_ = this_flow_log_ahead_count;
    return result;
}

} // namespace bp