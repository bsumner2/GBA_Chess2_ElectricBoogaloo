#include <GBAdev_types.h>
#include <GBAdev_memdef.h>
#include <GBAdev_memmap.h>

extern u16 KEY_CURR, KEY_PREV;

IWRAM_CODE void Chess_ISR_SyncKeys(void) {
  KEY_PREV=KEY_CURR;
  KEY_CURR = ~REG_KEY_STAT&KEY_FLAGS(ALL);
}

