/**
 * @file
 * @brief NES ROM file loading via raw UEFI file protocol.
 *
 * Bypasses ShellLib to avoid ShellOpenFileByName issues.
 * Uses EFI_SIMPLE_FILE_SYSTEM_PROTOCOL directly.
 */
#include <Uefi.h>
#include <Protocol/SimpleFileSystem.h>
#include <Guid/FileInfo.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/DebugLib.h>

#include "nes_rom.h"

EFI_STATUS
NesRomLoad (
  IN  CONST CHAR16  *FileName,
  OUT UINT8        **RomData,
  OUT UINTN         *RomSize
  )
{
  EFI_STATUS                       Status;
  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL  *Fs;
  EFI_FILE_PROTOCOL                *Root;
  EFI_FILE_PROTOCOL                *File;
  UINT64                            FileSize;
  UINTN                             BufferSize;

  *RomData = NULL;
  *RomSize = 0;

  /*
   * Locate the Simple File System protocol.
   */
  Status = gBS->LocateProtocol (
                  &gEfiSimpleFileSystemProtocolGuid,
                  NULL,
                  (VOID **)&Fs
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "NesRomLoad: LocateProtocol SFS failed - %r\n", Status));
    return Status;
  }
  DEBUG ((DEBUG_INFO, "NesRomLoad: SFS located\n"));

  /*
   * Open the root directory of the filesystem.
   */
  Status = Fs->OpenVolume (Fs, &Root);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "NesRomLoad: OpenVolume failed - %r\n", Status));
    return Status;
  }
  DEBUG ((DEBUG_INFO, "NesRomLoad: Root opened\n"));

  /*
   * Open the ROM file from the root directory.
   */
  Status = Root->Open (
                   Root,
                   &File,
                   (CHAR16 *)FileName,
                   EFI_FILE_MODE_READ,
                   0
                   );
  Root->Close (Root);

  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "NesRomLoad: Open '%s' failed - %r\n", FileName, Status));
    return Status;
  }
  DEBUG ((DEBUG_INFO, "NesRomLoad: File '%s' opened\n", FileName));

  /*
   * Get file size.
   */
  Status = File->GetInfo (
                   File,
                   &gEfiFileInfoGuid,
                   &BufferSize,
                   NULL
                   );
  if (Status != EFI_BUFFER_TOO_SMALL) {
    File->Close (File);
    return EFI_DEVICE_ERROR;
  }

  {
    UINTN             InfoSize = BufferSize + 64;
    EFI_FILE_INFO     *FileInfo;

    FileInfo = AllocatePool (InfoSize);
    if (FileInfo == NULL) {
      File->Close (File);
      return EFI_OUT_OF_RESOURCES;
    }

    Status = File->GetInfo (File, &gEfiFileInfoGuid, &InfoSize, FileInfo);
    if (EFI_ERROR (Status)) {
      FreePool (FileInfo);
      File->Close (File);
      return Status;
    }

    FileSize = FileInfo->FileSize;
    FreePool (FileInfo);
  }

  if (FileSize == 0 || FileSize > 0x100000) {
    File->Close (File);
    return EFI_LOAD_ERROR;
  }

  /*
   * Allocate buffer and read the file.
   */
  *RomSize = (UINTN)FileSize;
  *RomData = AllocatePool (*RomSize);
  if (*RomData == NULL) {
    File->Close (File);
    return EFI_OUT_OF_RESOURCES;
  }

  Status = File->Read (File, RomSize, *RomData);
  File->Close (File);

  if (EFI_ERROR (Status)) {
    FreePool (*RomData);
    *RomData = NULL;
    *RomSize = 0;
    return Status;
  }

  return EFI_SUCCESS;
}
