//###########################################################################
// FILE:   single_phase_inverter_180deg.c
// DEVICE: TMS320F28379D
//
// Single-phase full-bridge (H-bridge) inverter, 180-degree conduction mode.
// Pure square-wave output at the fundamental frequency (50 Hz). Each switch
// conducts for exactly half the fundamental cycle. Hardware dead-band is
// inserted within each leg to prevent shoot-through between top and bottom
// switches.
//
// Leg A -> EPWM1: S1 (top, EPWM1A / GPIO0), S2 (bottom, EPWM1B / GPIO1)
// Leg B -> EPWM2: S3 (top, EPWM2A / GPIO2), S4 (bottom, EPWM2B / GPIO3)
//
// 0   - 180 deg: S1 ON, S4 ON (diagonal pair) -> Vout = +Vdc
// 180 - 360 deg: S2 ON, S3 ON (diagonal pair) -> Vout = -Vdc
//###########################################################################

#include "F28x_Project.h"

// Design parameters
#define OUTPUT_FREQ_HZ  50UL       // Fundamental output frequency (Hz)
#define DEADBAND_COUNTS 5          // ~3.2 us at TBCLK_EFF_HZ = 1.5625 MHz

// TBCLK = EPWMCLK / (HSPCLKDIV * CLKDIV) = 100 MHz / (1 * 64) = 1.5625 MHz
// (Assumes 200 MHz SYSCLKOUT with EPWMCLK = SYSCLKOUT / 2)
#define TBCLK_EFF_HZ    1562500UL

// Up-count mode: Fsw = TBCLK_EFF / (TBPRD + 1) => TBPRD = TBCLK_EFF / Fsw - 1
#define PWM_TBPRD       (Uint16)(TBCLK_EFF_HZ / OUTPUT_FREQ_HZ - 1)

// Switching instant at exactly the 50% point (180-degree crossover)
#define PWM_CMPA_50PCT  (Uint16)((PWM_TBPRD + 1) / 2)

#ifndef TB_DIV64
#define TB_DIV64 6
#endif

void InitEPwm1_LegA(void);
void InitEPwm2_LegB(void);

void main(void)
{
    InitSysCtrl();      // PLL, SYSCLKOUT, watchdog
    InitGpio();         // Default GPIO to safe input state
    DINT;               // No interrupts used for fixed-frequency square wave
    InitPieCtrl();
    IER = 0x0000;
    IFR = 0x0000;
    InitPieVectTable();

    EALLOW;
    CpuSysRegs.PCLKCR2.bit.EPWM1 = 1;  // Enable clock to EPWM1 (Leg A)
    CpuSysRegs.PCLKCR2.bit.EPWM2 = 1;  // Enable clock to EPWM2 (Leg B)
    EDIS;

    InitEPwm1_LegA();
    InitEPwm2_LegB();

    for(;;)
    {
        // Fixed 50 Hz, 180-degree conduction: ePWM hardware free-runs
        // with zero CPU overhead once configured.
    }
}

//===========================================================================
// Leg A (EPWM1): S1 (top) HIGH for 0-180 deg, LOW for 180-360 deg
//===========================================================================
void InitEPwm1_LegA(void)
{
    EALLOW;
    GpioCtrlRegs.GPAPUD.bit.GPIO0  = 1; // Disable pull-up for clean switching
    GpioCtrlRegs.GPAPUD.bit.GPIO1  = 1;
    GpioCtrlRegs.GPAMUX1.bit.GPIO0 = 1; // GPIO0 -> EPWM1A (S1 gate)
    GpioCtrlRegs.GPAMUX1.bit.GPIO1 = 1; // GPIO1 -> EPWM1B (S2 gate)
    EDIS;

    // Time-Base: sets 50 Hz fundamental
    EPwm1Regs.TBCTL.bit.CTRMODE   = TB_COUNT_UP;
    EPwm1Regs.TBCTL.bit.PHSEN     = TB_DISABLE;
    EPwm1Regs.TBCTL.bit.HSPCLKDIV = TB_DIV1;
    EPwm1Regs.TBCTL.bit.CLKDIV    = TB_DIV64; // TBCLK_eff = 1.5625 MHz
    EPwm1Regs.TBPRD               = PWM_TBPRD;
    EPwm1Regs.TBPHS.bit.TBPHS     = 0;
    EPwm1Regs.TBCTR               = 0;

    // Counter-Compare: 180-degree switching instant
    EPwm1Regs.CMPCTL.bit.SHDWAMODE = CC_SHADOW;
    EPwm1Regs.CMPCTL.bit.LOADAMODE = CC_CTR_ZERO;
    EPwm1Regs.CMPA.bit.CMPA        = PWM_CMPA_50PCT;

    // Action-Qualifier: EPWM1A only (Dead-Band derives EPWM1B)
    EPwm1Regs.AQCTLA.bit.ZRO = AQ_SET;   // S1 ON at 0 deg
    EPwm1Regs.AQCTLA.bit.CAU = AQ_CLEAR; // S1 OFF at 180 deg

    // Dead-Band: generates complementary S2 (EPWM1B) with shoot-through gap
    EPwm1Regs.DBCTL.bit.OUT_MODE = DB_FULL_ENABLE;
    EPwm1Regs.DBCTL.bit.POLSEL   = DB_ACTV_HIC;
    EPwm1Regs.DBCTL.bit.IN_MODE  = DBA_ALL;
    EPwm1Regs.DBRED.bit.DBRED    = DEADBAND_COUNTS; // S1 turn-on delay
    EPwm1Regs.DBFED.bit.DBFED    = DEADBAND_COUNTS; // S2 turn-on delay
}

//===========================================================================
// Leg B (EPWM2): S3 (top) is the exact inverse of S1 so diagonal pairs
// (S1+S4 and S2+S3) switch together to produce +Vdc / -Vdc.
//===========================================================================
void InitEPwm2_LegB(void)
{
    EALLOW;
    GpioCtrlRegs.GPAPUD.bit.GPIO2  = 1;
    GpioCtrlRegs.GPAPUD.bit.GPIO3  = 1;
    GpioCtrlRegs.GPAMUX1.bit.GPIO2 = 1; // GPIO2 -> EPWM2A (S3 gate)
    GpioCtrlRegs.GPAMUX1.bit.GPIO3 = 1; // GPIO3 -> EPWM2B (S4 gate)
    EDIS;

    // Time-Base: identical frequency/period to Leg A
    EPwm2Regs.TBCTL.bit.CTRMODE   = TB_COUNT_UP;
    EPwm2Regs.TBCTL.bit.PHSEN     = TB_DISABLE;
    EPwm2Regs.TBCTL.bit.HSPCLKDIV = TB_DIV1;
    EPwm2Regs.TBCTL.bit.CLKDIV    = TB_DIV64;
    EPwm2Regs.TBPRD               = PWM_TBPRD;
    EPwm2Regs.TBPHS.bit.TBPHS     = 0;
    EPwm2Regs.TBCTR               = 0;

    // Counter-Compare: same 180-degree switching instant
    EPwm2Regs.CMPCTL.bit.SHDWAMODE = CC_SHADOW;
    EPwm2Regs.CMPCTL.bit.LOADAMODE = CC_CTR_ZERO;
    EPwm2Regs.CMPA.bit.CMPA        = PWM_CMPA_50PCT;

    // Action-Qualifier: exact inverse of Leg A's EPWM1A
    EPwm2Regs.AQCTLA.bit.ZRO = AQ_CLEAR; // S3 OFF at 0 deg
    EPwm2Regs.AQCTLA.bit.CAU = AQ_SET;   // S3 ON at 180 deg

    // Dead-Band: generates complementary S4 (EPWM2B) with shoot-through gap
    EPwm2Regs.DBCTL.bit.OUT_MODE = DB_FULL_ENABLE;
    EPwm2Regs.DBCTL.bit.POLSEL   = DB_ACTV_HIC;
    EPwm2Regs.DBCTL.bit.IN_MODE  = DBA_ALL;
    EPwm2Regs.DBRED.bit.DBRED    = DEADBAND_COUNTS;
    EPwm2Regs.DBFED.bit.DBFED    = DEADBAND_COUNTS;
}
