/**
 * @file
 * @brief NES Controller emulation (C port of Controller.cpp).
 */
#include "smb_engine.h"

VOID
ControllerInit (
  OUT Controller  *Ctrl
  )
{
  UINTN i;
  for (i = 0; i < 8; i++) {
    Ctrl->button_states[i] = FALSE;
  }
  Ctrl->button_index = 0;
  Ctrl->strobe       = 1;
}

UINT8
ControllerReadByte (
  IN Controller  *Ctrl
  )
{
  UINT8 value = 1;

  if (Ctrl->button_index < 8) {
    value = Ctrl->button_states[Ctrl->button_index] ? 0x41 : 0x40;
  }

  if ((Ctrl->strobe & 0x01) == 0) {
    Ctrl->button_index++;
  }

  return value;
}

VOID
ControllerSetButtonState (
  IN OUT Controller  *Ctrl,
  IN     UINT8        Button,
  IN     BOOLEAN      State
  )
{
  if (Button < 8) {
    Ctrl->button_states[Button] = State;
  }
}

VOID
ControllerWriteByte (
  IN OUT Controller  *Ctrl,
  IN     UINT8        Value
  )
{
  if ((Value & 0x01) == 0 && (Ctrl->strobe & 0x01) == 1) {
    Ctrl->button_index = 0;
  }
  Ctrl->strobe = Value;
}
