#include <GBAdev_util_macros.h>
#include <GBAdev_memmap.h>
#include <GBAdev_memdef.h>
#include <GBAdev_IRQ.h>



void Chess_Engine_SetupKeySync(u16 keys) {
  if (REG_KEY_CNT&REG_FLAG(KEY_CNT, IRQ))
    return; 
  extern IWRAM_CODE void Chess_ISR_SyncKeys(void);
  REG_IME = 0;
  REG_IE |= IRQ_FLAG(KEYPAD);
  ISR_Add_Callback(IRQ_KEYPAD, 0, Chess_ISR_SyncKeys);
  REG_KEY_CNT = REG_VALUE(KEY_CNT, KEYFLAGS, keys)|REG_FLAG(KEY_CNT, IRQ);
  REG_IME = 1;
}
