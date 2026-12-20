#ifndef _BIGOPROM_MARIO_COMMON_H
#define _BIGOPROM_MARIO_COMMON_H

#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/DebugLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/BaseLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/IoLib.h>
#include <Protocol/PciIo.h>
#include <IndustryStandard/Pci.h>

//
// CH366 默认 VID/DID(与 Flash option ROM 头/24C02 配置一致)
//
#define CH366_VENDOR_ID 0x1C00
#define CH366_DEVICE_ID 0x4349

//
// Flash 布局(1MB, SST25VF080B):
//   0x00000 - 0x07FFF  32KB  option ROM 主程序(BigOprom_Mario.rom, BIOS 自动加载)
//   0x08000 - 0x0800F   16B  载荷头(MARIO_PAYLOAD_HEADER, 魔数 "MRM1")
//   0x08010 - ...      阶段 2 载荷 SmbUefi.efi(马里奥游戏, 约 416KB)
//
#define FLASH_PAYLOAD_OFFSET  0x8000
#define FLASH_READ_CHUNK      0x8000          // 每次 SPI 读 32KB(一个片选周期)
#define MARIO_MAGIC           "MRM1"

#pragma pack(1)
typedef struct {
  UINT8     Magic[4];       // "MRM1"
  UINT32    Size;           // 载荷(SmbUefi.efi)字节数
  UINT32    Reserved[2];
} MARIO_PAYLOAD_HEADER;
#pragma pack()

#define MARIO_MAX_PAYLOAD  (1024 * 1024 - FLASH_PAYLOAD_OFFSET - sizeof (MARIO_PAYLOAD_HEADER))

//
// 全局变量
//
extern UINT16                         MyIoBaseAddr;
extern EFI_DRIVER_BINDING_PROTOCOL    gBlankDrvDriverBinding;
extern EFI_COMPONENT_NAME_PROTOCOL    gBlankDrvComponentName;
extern EFI_COMPONENT_NAME2_PROTOCOL   gBlankDrvComponentName2;

//
// Driver Binding
//
EFI_STATUS
EFIAPI
BlankDrvDriverBindingSupported (
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   Controller,
  IN EFI_DEVICE_PATH_PROTOCOL     *RemainingDevicePath OPTIONAL
  );

EFI_STATUS
EFIAPI
BlankDrvDriverBindingStart (
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   Controller,
  IN EFI_DEVICE_PATH_PROTOCOL     *RemainingDevicePath OPTIONAL
  );

EFI_STATUS
EFIAPI
BlankDrvDriverBindingStop (
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   Controller,
  IN UINTN                        NumberOfChildren,
  IN EFI_HANDLE                   *ChildHandleBuffer OPTIONAL
  );

EFI_STATUS
EFIAPI
DefaultUnload (
  IN EFI_HANDLE  ImageHandle
  );

//
// Component Name
//
EFI_STATUS
EFIAPI
BlankDrvComponentNameGetDriverName (
  IN  EFI_COMPONENT_NAME_PROTOCOL  *This,
  IN  CHAR8                        *Language,
  OUT CHAR16                       **DriverName
  );

EFI_STATUS
EFIAPI
BlankDrvComponentNameGetControllerName (
  IN  EFI_COMPONENT_NAME_PROTOCOL  *This,
  IN  EFI_HANDLE                   ControllerHandle,
  IN  EFI_HANDLE                   ChildHandle OPTIONAL,
  IN  CHAR8                        *Language,
  OUT CHAR16                       **ControllerName
  );

#endif
