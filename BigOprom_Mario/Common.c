#include "Common.h"

/**
  毫秒级延时。
**/
VOID
Delayms (IN UINTN ms)
{
  gBS->Stall (ms * 1000);
}
