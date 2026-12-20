/** @file
  BigOprom_Mario — CH366 PCIe option ROM 两段式加载器(阶段 1)。

  Flash 布局(1MB, SST25VF080B):
    0x00000 - 0x07FFF  32KB  option ROM 本驱动(BigOprom_Mario.rom, BIOS 自动加载)
    0x08000 - 0x0800F   16B  载荷头(MARIO_PAYLOAD_HEADER, 魔数 "MRM1")
    0x08010 - ...      阶段 2 载荷 SmbUefi.efi(马里奥游戏, 约 416KB)

  流程:
    1) 本驱动作为 UEFI_DRIVER 被 PciBus 从 option ROM 加载;
    2) Driver Binding Start() 读 CH366 I/O BAR 并使能 I/O;
    3) 用 CH366 SPI(SPIDR 快通道)把载荷从 Flash 读进内存;
    4) LoadImage + StartImage 启动马里奥游戏(阶段 2),游戏内 ESC 退出后返回本驱动。
**/

#include "Common.h"
#include "Ch366Spi.h"

UINT16 MyIoBaseAddr = 0;

EFI_DRIVER_BINDING_PROTOCOL gBlankDrvDriverBinding = {
  BlankDrvDriverBindingSupported,
  BlankDrvDriverBindingStart,
  BlankDrvDriverBindingStop,
  0xa,
  NULL,
  NULL
};

/**
  从 Flash 0x8000 读出载荷头 + SmbUefi.efi,LoadImage 后在内存中启动。
**/
STATIC
EFI_STATUS
LoadAndRunMario (
  IN EFI_HANDLE  ParentImageHandle
  )
{
  EFI_STATUS            Status;
  MARIO_PAYLOAD_HEADER  Header;
  UINT8                 *Image;
  UINT32                Offset;
  UINT32                Chunk;
  EFI_HANDLE            ChildHandle;

  Ch366SpiFlashRead (FLASH_PAYLOAD_OFFSET, (UINT8 *)&Header, sizeof (Header));
  if (CompareMem (Header.Magic, MARIO_MAGIC, 4) != 0) {
    Print (
      L"BigOprom_Mario: no Mario payload at 0x%X (magic=%02x %02x %02x %02x).\r\n",
      FLASH_PAYLOAD_OFFSET,
      Header.Magic[0],
      Header.Magic[1],
      Header.Magic[2],
      Header.Magic[3]
      );
    return EFI_NOT_FOUND;
  }

  if (Header.Size == 0 || Header.Size > MARIO_MAX_PAYLOAD) {
    Print (L"BigOprom_Mario: bad payload size 0x%X.\r\n", Header.Size);
    return EFI_LOAD_ERROR;
  }

  Print (L"BigOprom_Mario: payload %u bytes, reading from flash ...\r\n", Header.Size);

  Image = AllocatePool (Header.Size);
  if (Image == NULL) {
    Print (L"BigOprom_Mario: out of memory (%u bytes).\r\n", Header.Size);
    return EFI_OUT_OF_RESOURCES;
  }

  for (Offset = 0; Offset < Header.Size; Offset += Chunk) {
    Chunk = Header.Size - Offset;
    if (Chunk > FLASH_READ_CHUNK) {
      Chunk = FLASH_READ_CHUNK;
    }
    Ch366SpiFlashRead (FLASH_PAYLOAD_OFFSET + sizeof (Header) + Offset, Image + Offset, Chunk);
  }

  if (Image[0] != 'M' || Image[1] != 'Z') {
    Print (L"BigOprom_Mario: payload is not a PE image.\r\n");
    FreePool (Image);
    return EFI_LOAD_ERROR;
  }

  if (gST->ConIn == NULL) {
    Print (L"BigOprom_Mario: no console input (ConIn), cannot run Mario.\r\n");
    FreePool (Image);
    return EFI_UNSUPPORTED;
  }

  Print (L"BigOprom_Mario: starting Mario, ESC exits ...\r\n");

  Status = gBS->LoadImage (FALSE, ParentImageHandle, NULL, Image, Header.Size, &ChildHandle);
  if (EFI_ERROR (Status)) {
    Print (L"BigOprom_Mario: LoadImage failed (%r).\r\n", Status);
    FreePool (Image);
    return Status;
  }

  // 游戏循环没有退出时限,运行期间关闭固件看门狗,退出后恢复 5 分钟
  gBS->SetWatchdogTimer (0, 0, 0, NULL);
  Status = gBS->StartImage (ChildHandle, NULL, NULL);
  gBS->SetWatchdogTimer (5 * 60, 0, 0, NULL);

  Print (L"BigOprom_Mario: Mario exited (%r).\r\n", Status);

  FreePool (Image);
  return Status;
}

/**
  The user Entry Point for module BigOprom_Mario.
**/
EFI_STATUS
EFIAPI
UefiMain (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;

  Status = EfiLibInstallDriverBindingComponentName2 (
             ImageHandle,
             SystemTable,
             &gBlankDrvDriverBinding,
             ImageHandle,
             &gBlankDrvComponentName,
             &gBlankDrvComponentName2
             );
  ASSERT_EFI_ERROR (Status);

  return Status;
}

EFI_STATUS
EFIAPI
BlankDrvDriverBindingSupported (
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   Controller,
  IN EFI_DEVICE_PATH_PROTOCOL     *RemainingDevicePath OPTIONAL
  )
{
  EFI_STATUS           Status;
  UINT16               MyVendorID = 0;
  UINT16               MyDeviceID = 0;
  EFI_PCI_IO_PROTOCOL  *PciIo;

  Status = gBS->OpenProtocol (
                  Controller,
                  &gEfiPciIoProtocolGuid,
                  (VOID **)&PciIo,
                  This->DriverBindingHandle,
                  Controller,
                  EFI_OPEN_PROTOCOL_BY_DRIVER
                  );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = PciIo->Pci.Read (PciIo, EfiPciIoWidthUint16, 0, 1, &MyVendorID);
  if (EFI_ERROR (Status)) {
    goto Done;
  }
  Status = PciIo->Pci.Read (PciIo, EfiPciIoWidthUint16, 2, 1, &MyDeviceID);
  if (EFI_ERROR (Status)) {
    goto Done;
  }

  Status = EFI_SUCCESS;
  if (MyVendorID != CH366_VENDOR_ID || MyDeviceID != CH366_DEVICE_ID) {
    Status = EFI_UNSUPPORTED;
  }

Done:
  gBS->CloseProtocol (
         Controller,
         &gEfiPciIoProtocolGuid,
         This->DriverBindingHandle,
         Controller
         );

  return Status;
}

EFI_STATUS
EFIAPI
BlankDrvDriverBindingStart (
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   Controller,
  IN EFI_DEVICE_PATH_PROTOCOL     *RemainingDevicePath OPTIONAL
  )
{
  EFI_STATUS           Status;
  EFI_PCI_IO_PROTOCOL  *PciIo;
  UINT8                Status_Command = 0;

  Status = gBS->OpenProtocol (
                  Controller,
                  &gEfiPciIoProtocolGuid,
                  (VOID **)&PciIo,
                  This->DriverBindingHandle,
                  Controller,
                  EFI_OPEN_PROTOCOL_BY_DRIVER
                  );
  if (EFI_ERROR (Status)) {
    goto Done;
  }

  // 读 I/O BAR(base address, config 0x10)
  Status = PciIo->Pci.Read (PciIo, EfiPciIoWidthUint16, 0x10, 1, &MyIoBaseAddr);
  if (EFI_ERROR (Status)) {
    goto Done;
  }

  // 使能 I/O / Memory / Bus Master
  Status = PciIo->Pci.Read (PciIo, EfiPciIoWidthUint8, 0x4, 1, &Status_Command);
  if (EFI_ERROR (Status)) {
    goto Done;
  }
  Status_Command |= 0x07;
  Status = PciIo->Pci.Write (PciIo, EfiPciIoWidthUint8, 0x4, 1, &Status_Command);
  if (EFI_ERROR (Status)) {
    goto Done;
  }

  MyIoBaseAddr = (UINT16)(MyIoBaseAddr & 0xFFFE);   // 清 bit0
  Ch366SpiSetIoBase (MyIoBaseAddr);

  Print (L"BigOprom_Mario: CH366 at I/O base 0x%X\r\n", MyIoBaseAddr);

  Status = LoadAndRunMario (This->DriverBindingHandle);

Done:
  return Status;
}

EFI_STATUS
EFIAPI
BlankDrvDriverBindingStop (
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   Controller,
  IN UINTN                        NumberOfChildren,
  IN EFI_HANDLE                   *ChildHandleBuffer OPTIONAL
  )
{
  gBS->CloseProtocol (
         Controller,
         &gEfiPciIoProtocolGuid,
         This->DriverBindingHandle,
         Controller
         );
  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
DefaultUnload (
  IN EFI_HANDLE  ImageHandle
  )
{
  EFI_STATUS                    Status;
  EFI_HANDLE                    *DeviceHandleBuffer = NULL;
  UINTN                         DeviceHandleCount   = 0;
  UINTN                         Index;
  EFI_DRIVER_BINDING_PROTOCOL   *DriverBinding;
  EFI_COMPONENT_NAME_PROTOCOL   *ComponentName;
  EFI_COMPONENT_NAME2_PROTOCOL  *ComponentName2;

  Status = gBS->LocateHandleBuffer (
                  AllHandles,
                  NULL,
                  NULL,
                  &DeviceHandleCount,
                  &DeviceHandleBuffer
                  );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  for (Index = 0; Index < DeviceHandleCount; Index++) {
    gBS->DisconnectController (DeviceHandleBuffer[Index], ImageHandle, NULL);
  }

  for (Index = 0; Index < DeviceHandleCount; Index++) {
    Status = gBS->HandleProtocol (
                    DeviceHandleBuffer[Index],
                    &gEfiDriverBindingProtocolGuid,
                    (VOID **)&DriverBinding
                    );
    if (EFI_ERROR (Status)) {
      continue;
    }
    if (DriverBinding->ImageHandle != ImageHandle) {
      continue;
    }
    gBS->UninstallProtocolInterface (
           ImageHandle,
           &gEfiDriverBindingProtocolGuid,
           DriverBinding
           );
    Status = gBS->HandleProtocol (
                    DeviceHandleBuffer[Index],
                    &gEfiComponentNameProtocolGuid,
                    (VOID **)&ComponentName
                    );
    if (!EFI_ERROR (Status)) {
      gBS->UninstallProtocolInterface (
             ImageHandle,
             &gEfiComponentNameProtocolGuid,
             ComponentName
             );
    }
    Status = gBS->HandleProtocol (
                    DeviceHandleBuffer[Index],
                    &gEfiComponentName2ProtocolGuid,
                    (VOID **)&ComponentName2
                    );
    if (!EFI_ERROR (Status)) {
      gBS->UninstallProtocolInterface (
             ImageHandle,
             &gEfiComponentName2ProtocolGuid,
             ComponentName2
             );
    }
  }

  if (DeviceHandleBuffer != NULL) {
    gBS->FreePool (DeviceHandleBuffer);
  }

  return EFI_SUCCESS;
}
