/**
 * @file
 * @brief Core macros for the SMB game engine (C port).
 *
 * Original: SMB.hpp
 * Changes: removed Boost dependency, updated JSR/M/W macros for C
 */
#ifndef SMB_H
#define SMB_H

#include "smb_constants.h"
#include "smb_engine.h"
#include "smb_data_macros.h"

/*
 * M(addr) - Read/write a byte from NES address space via MemoryAccess-style
 * wrapper. In C, this is no longer an object with operator overloading.
 * Instead, M(addr) is used in different contexts:
 *
 *   Read:  a = M(addr)    -> handled by conversion script as smb_set_a(engine, smb_peek(engine, addr))
 *   Write: M(addr) = a    -> handled by conversion script as smb_poke(engine, addr, smb_get_a(engine))
 *
 * The M macro is kept for the conversion script to recognize and transform.
 * In the final C code, these will be replaced by explicit function calls.
 */
#define M(addr) SmbPeek (Engine, (addr))

/*
 * W(addr) - Read a 16-bit word from emulated memory (little-endian).
 */
#define W(addr) SmbReadWord (Engine, (addr))

/*
 * JSR - Jump to SubRoutine. Pushes a return index onto the call stack,
 * jumps to the given goto label, and defines a Return_N label for the
 * return dispatch switch.
 */
#define JSR(engine, subroutine, index) \
  SmbPushReturnIndex ((engine), (index)); \
  goto subroutine; \
  Return_##index:

/*
 * HIBYTE - Extract the high byte of a 16-bit value.
 */
#define HIBYTE(v) ((UINT8)(((v) >> 8) & 0xff))

/*
 * LOBYTE - Extract the low byte of a 16-bit value.
 */
#define LOBYTE(v) ((UINT8)((v) & 0xff))

#endif /* SMB_H */
