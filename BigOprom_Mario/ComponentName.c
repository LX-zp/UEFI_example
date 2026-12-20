/** @file
  UEFI Component Name(2) protocol implementation for BigOprom_Mario driver.
**/

#include "Common.h"

GLOBAL_REMOVE_IF_UNREFERENCED EFI_COMPONENT_NAME_PROTOCOL gBlankDrvComponentName = {
  BlankDrvComponentNameGetDriverName,
  BlankDrvComponentNameGetControllerName,
  "eng"
};

GLOBAL_REMOVE_IF_UNREFERENCED EFI_COMPONENT_NAME2_PROTOCOL gBlankDrvComponentName2 = {
  (EFI_COMPONENT_NAME2_GET_DRIVER_NAME)BlankDrvComponentNameGetDriverName,
  (EFI_COMPONENT_NAME2_GET_CONTROLLER_NAME)BlankDrvComponentNameGetControllerName,
  "en"
};

GLOBAL_REMOVE_IF_UNREFERENCED EFI_UNICODE_STRING_TABLE mBlankDrvDriverNameTable[] = {
  { "eng;en", (CHAR16 *)L"BigOprom_Mario Option Rom" },
  { NULL, NULL }
};

EFI_STATUS
EFIAPI
BlankDrvComponentNameGetDriverName (
  IN  EFI_COMPONENT_NAME_PROTOCOL  *This,
  IN  CHAR8                        *Language,
  OUT CHAR16                       **DriverName
  )
{
  return LookupUnicodeString2 (
           Language,
           This->SupportedLanguages,
           mBlankDrvDriverNameTable,
           DriverName,
           (BOOLEAN)(This == &gBlankDrvComponentName)
           );
}

EFI_STATUS
EFIAPI
BlankDrvComponentNameGetControllerName (
  IN  EFI_COMPONENT_NAME_PROTOCOL  *This,
  IN  EFI_HANDLE                   ControllerHandle,
  IN  EFI_HANDLE                   ChildHandle OPTIONAL,
  IN  CHAR8                        *Language,
  OUT CHAR16                       **ControllerName
  )
{
  return EFI_UNSUPPORTED;
}
