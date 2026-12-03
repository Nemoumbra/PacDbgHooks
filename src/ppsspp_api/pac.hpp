#pragma once

#include <optional>
#include <string_view>

#include "CommonTypes.h"

inline constexpr u32 MAKE_PAC_SIGNATURE(u8 class_id, u16 instr_id) {
    return (0x25 << 24) | (class_id << 16) | (instr_id & 0xFF) << 8 | (instr_id >> 8);
}
inline constexpr u8 PAC_CLASS_ID(u32 signature) { return (signature >> 16) & 0xFF; }
inline constexpr u16 PAC_INSTR_ID(u32 signature) {
    u16 byteswapped = signature & 0xFFFF;
    return (byteswapped & 0xFF) << 8 | (byteswapped >> 8);
}

struct PacFlags {
    u32 ptr;
    u32 capacity;
};
struct PacVars {
    u32 iptr;
    u32 icount;

    u32 fptr;
    u32 fcount;
};
struct PacArray {
    u32 ptr;
    u32 count;
    u32 current;
};

struct PacPosition {
    u32 pac_start;
    u32 offset;
    std::optional<std::string_view> file_name;
    u32 file_size;
    u32 instruction_signature;
    const char *instruction_name;

    u32 get_pc() const { return pac_start + offset; }
    u8 get_class_id() const { return PAC_CLASS_ID(instruction_signature); }
    u16 get_instr_id() const { return PAC_INSTR_ID(instruction_signature); }
};

enum class PacInsturctionExecProgress {
    Normal = 0,
    Incomplete,
    StartNotFound,
};

struct PacExecBlock {
    u32 callstack_size;
    PacPosition callstack[15];
    u32 status;

    const PacPosition &get_callstack_item(u32 level) const {
        // _assert_msg_(level < 15, "Invalid PAC stack item requested: %d", level);
        return callstack[level];
    }
    PacPosition &get_callstack_item(u32 level) {
        // _assert_msg_(level < 15, "Invalid PAC stack item requested: %d", level);
        return callstack[level];
    }

    const PacPosition &get_top() const { return get_callstack_item(callstack_size - 1); }
    PacPosition &get_top() { return get_callstack_item(callstack_size - 1); }
};

struct PacState {
    u32 ctx_id;
    u32 ctx_addr;

    u32 blk;
    PacExecBlock blocks[3];

    PacFlags flags;
    PacVars globals;
    PacVars locals;
    PacArray array;

    u32 parent_ctx_addr;
    u32 group_id;
    u32 script_label_table_addr;

    PacInsturctionExecProgress instruction_exec_progress;

    const PacExecBlock &get_block(u32 index) const {
        // _assert_msg_(index < 3, "Invalid PAC block requested: %d", index);
        return blocks[index];
    }
    PacExecBlock &get_block(u32 index) {
        // _assert_msg_(index < 3, "Invalid PAC block requested: %d", index);
        return blocks[index];
    }

    const PacExecBlock &cur_block() const { return get_block(blk); }
    PacExecBlock &cur_block() { return get_block(blk); }

    const PacPosition &top() const { return cur_block().get_top(); }
    PacPosition &top() { return cur_block().get_top(); }
};

inline u64 MakePacStateFlowId(const PacState &state) {
    u32 ctx_addr = state.ctx_addr;
    u32 block_index = state.blk;
    u32 file_start_addr = state.top().pac_start;

    u64 high = ((u64)ctx_addr | block_index) << 32;
    u64 low = file_start_addr;
    u64 result = high | low;
    return result;
}