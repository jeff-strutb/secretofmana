/*
 * dsp.c: writing the DSP's registers.
 */
#include "driver.h"

/*
 * @routine SPC:061B WriteDsp
 * WHAT IT DOES: Writes one register of the DSP.
 * HOW: Its number to DSP_ADDRESS, then the value to DSP_DATA.
 * WAITS: no.
 * Entry: Y the register, A the value. Exit: A, X and Y kept.
 */
void WriteDsp(u8 dsp_register, u8 value)
{
    wr8(DSP_ADDRESS, dsp_register);
    wr8(DSP_DATA, value);
}
