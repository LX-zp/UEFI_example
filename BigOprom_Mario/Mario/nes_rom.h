/**
 * @file
 * @brief NES ROM file loading for UEFI.
 */
#ifndef NES_ROM_H
#define NES_ROM_H

#include <Uefi.h>

/**
 * Load a NES ROM file from the UEFI filesystem.
 *
 * @param[in]  FileName   Path to the ROM file (wide string).
 * @param[out] RomData    Pointer to allocated ROM buffer (caller must FreePool).
 * @param[out] RomSize    Size of the ROM data in bytes.
 *
 * @return EFI_SUCCESS on success, error code otherwise.
 */
EFI_STATUS
NesRomLoad (
  IN  CONST CHAR16  *FileName,
  OUT UINT8        **RomData,
  OUT UINTN         *RomSize
  );

#endif /* NES_ROM_H */
