/**
 * @file
 * @brief NES Controller emulation (C port).
 */
#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <Uefi.h>

/* Button indices */
#define BUTTON_A      0
#define BUTTON_B      1
#define BUTTON_SELECT 2
#define BUTTON_START  3
#define BUTTON_UP     4
#define BUTTON_DOWN   5
#define BUTTON_LEFT   6
#define BUTTON_RIGHT  7

typedef struct {
  BOOLEAN button_states[8];
  UINT8   button_index;
  UINT8   strobe;
} Controller;

VOID
ControllerInit (
  OUT Controller  *Ctrl
  );

UINT8
ControllerReadByte (
  IN Controller  *Ctrl
  );

VOID
ControllerSetButtonState (
  IN OUT Controller  *Ctrl,
  IN     UINT8        Button,
  IN     BOOLEAN      State
  );

VOID
ControllerWriteByte (
  IN OUT Controller  *Ctrl,
  IN     UINT8        Value
  );

#endif /* CONTROLLER_H */
