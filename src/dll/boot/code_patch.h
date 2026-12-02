#pragma once

#include <windows.h>

#include <cstddef>

// The import table entry through which `module` calls `function` of `library`, or nullptr.
void** find_import(HMODULE module, const char* library, const char* function);

// True if the game code at `address` holds exactly these bytes.
bool has_code_bytes(const unsigned char* address, const unsigned char* expected, std::size_t count);

// Writes a 5-byte near jump into a buffer that will run at `from`.
void write_jump(unsigned char* from, const void* to);

// New code that runs the first `count` bytes at `address` and jumps back behind them; nullptr without memory.
// The bytes must be whole, position-independent instructions.
void* make_trampoline(const unsigned char* address, std::size_t count);

// Replaces `count` (5 or more) bytes of game code with a jump to `to`, padded with nops.
bool patch_code_with_jump(unsigned char* address, std::size_t count, const void* to);

// Overwrites one byte of game code.
bool patch_code_byte(unsigned char* address, unsigned char value);

// Points the 5-byte near call at `call` to `to`.
bool patch_call_target(unsigned char* call, const void* to);

// Makes the 6-byte `call [import]` at `call` take its target from `slot`, which must outlive the game code.
bool patch_import_call(unsigned char* call, const void* slot);
