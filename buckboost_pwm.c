//###########################################################################
// FILE:   buckboost_pwm.c
// DEVICE: TMS320F28379D
//
// Generates a single, fixed-duty, center-aligned PWM on GPIO0 (EPWM1A) to
// drive the switch of a single-switch buck-boost converter using EPWM1 in
// up-down (symmetric) count mode.
//###########################################################################

#include "F28x_Project.h"

// Design parameters
#define SWITCHING_FREQ_HZ 50000UL      // Desired switching frequency, Fsw (Hz)
#define TARGET_DUTY       0.40         // Desired duty ratio D (0.0 - 1.0)

// TBCLK = EPWMCLK / (HSPCLKDIV * CLKDIV) = 100 MHz / (1 * 1) = 100 MHz
#define TBCLK_HZ          100000000UL

// Up-down count mode: Fsw = TBCLK / (2 * TBPRD) => TBPRD = TBCLK / (2 * Fsw)
#define PWM_TBPRD         (Uint16)(TBCLK_HZ / (2UL * SWITCHING_FREQ_HZ))

void InitEPwm1_BuckBoost(void);

void main(void)
{
    InitSysCtrl();      // PLL, SYSCLKOUT, watchdog
    InitGpio();         // Default GPIO to safe input state
    DINT;               // No interrupts used in fixed-duty mode
    InitPieCtrl();
    IER = 0x0000;
    IFR = 0x0000;
    InitPieVectTable();

    EALLOW;
    CpuSysRegs.PCLKCR2.bit.EPWM1 = 1;  // Enable clock to EPWM1
    EDIS;

    InitEPwm1_BuckBoost();

    for(;;)
    {
        // Hardware ePWM free-runs on GPIO0 (EPWM1A) with zero CPU overhead
    }
}

void InitEPwm1_BuckBoost(void)
{
    EALLOW;
    GpioCtrlRegs.GPAPUD.bit.GPIO0  = 1; // Disable pull-up for clean switching
    GpioCtrlRegs.GPAMUX1.bit.GPIO0 = 1; // GPIO0 -> EPWM1A
    EDIS;

    // Time-Base: sets switching frequency (symmetric center-aligned)
    EPwm1Regs.TBCTL.bit.CTRMODE   = TB_COUNT_UPDOWN;
    EPwm1Regs.TBCTL.bit.PHSEN     = TB_DISABLE;
    EPwm1Regs.TBCTL.bit.HSPCLKDIV = TB_DIV1;
    EPwm1Regs.TBCTL.bit.CLKDIV    = TB_DIV1; // TBCLK = 100 MHz
    EPwm1Regs.TBPRD               = PWM_TBPRD;
    EPwm1Regs.TBPHS.bit.TBPHS     = 0;
    EPwm1Regs.TBCTR               = 0;

    // Counter-Compare: sets duty cycle (glitch-free shadow load at CTR = 0)
    EPwm1Regs.CMPCTL.bit.SHDWAMODE = CC_SHADOW;
    EPwm1Regs.CMPCTL.bit.LOADAMODE = CC_CTR_ZERO;
    // Duty = (TBPRD - CMPA) / TBPRD => CMPA = TBPRD * (1 - D)
    EPwm1Regs.CMPA.bit.CMPA        = (Uint16)((float)PWM_TBPRD * (1.0 - TARGET_DUTY));

    // Action-Qualifier: turns compare events into pin states
    EPwm1Regs.AQCTLA.bit.CAU = AQ_SET;   // EPWM1A HIGH when CTR = CMPA (up)
    EPwm1Regs.AQCTLA.bit.CAD = AQ_CLEAR; // EPWM1A LOW when CTR = CMPA (down)
}
