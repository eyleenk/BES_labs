/*
    Lab12 - Low power mode

    Complete Port F initialization and finish SysTick init and analog_temp.c functions.
*/

#include "verify.h"
#include "analog_temp.h"
#include "tm4c123gh6pm.h"

void RunMode(void);
void SleepMode(void);
void PortFInit(void);
void SysTickInit(void);
void Delay2s(void);

int main(void) {
    PortFInit();
    TempSensorInit();
    BESGrader();
    //RunMode(); // Comment out if using SleepMode()
    SleepMode(); // Comment out if using RunMode()
    return 0;
}

/*
    \brief Makes the uC work all the time (CPU usage is 100%).
    \param None
    \note None
*/
void RunMode(void) {
    UARTprintf("Starting Run mode.\n");
    while (true) {
        Delay2s();
        GetTemp();
    }
}

/*
    \brief Exits the main function and executes the WFI assembly instruction to wake up from sleep
    mode only when the interrupt is recognised.
    \param None
    \note None
*/
void SleepMode(void) {
    SysTickInit();
    UARTprintf("Starting Sleep mode.\n");
    __asm("    wfi\n"); // Wait For Interrupt (enter Sleep Mode)
}

/*
    \brief Initialisation of the PF3 and PF1 ports of the Port F.
    \param None
    \return None
*/
void PortFInit(void) {
    SYSCTL_RCGCGPIO_R |= 0x20;              // 1) Aktiveerib port F kella
    while (!(SYSCTL_PRGPIO_R & 0x20)) {}    // 2)Annab aega kella aktiveerimiseks
    GPIO_PORTF_AMSEL_R &= ~0x0A;            // 2) Keelab PF3 ja PF1 analoog fn
    GPIO_PORTF_PCTL_R &= ~0x0000F0F0;       // 3) Lubab PF3 ja PF1 digitaalse fn
    GPIO_PORTF_DIR_R |= 0x0A;               // 4) PF3 PF1 väljundiks
    GPIO_PORTF_AFSEL_R &= ~0x0A;            // 5) Keelab PF3 ja PF1 alternatiivsed funktsiooni
    GPIO_PORTF_PUR_R &= ~0x0A;              // 6) Keelab PF3 ja PF1 pull-up takistid
    GPIO_PORTF_DEN_R |= 0x0A;               // 7) Lubab PF3 ja PF1 digitaalse input/output fn
}

/* 
    \brief Subroutine initializes SysTick periodic interrupts with
    precision internal oscillator (PIOSC) divided by 4.
    \param None
    \return None
    \note Initialize SysTick interrupts to trigger every 2 s.
*/
void SysTickInit(void) {
    NVIC_ST_CTRL_R = 0;             // Disable SysTick during setup
    NVIC_ST_RELOAD_R = 8000000 - 1; /* SysTick laadimisregister NVIC_ST_RELOAD_R on 24-bitine, seega maksimaalne väärtus on
   2^24 - 1 ehk 16 777 215 (16 MHz juures vajaks 2 s 32 000 000 tiksu, mis ei mahu registrisse).
   Kasutame PIOSC/4 taktsignaali (määrates NVIC_ST_CTRL_R registris CLK_SRC = 0):
   - PIOSC on 16 MHz -> PIOSC / 4 = 4 MHz
   - 4 MHz * 2 s = 8 000 000 tiksu
   - Kuna taimer loendab nullini (null kaasa arvatud), kirjutame NVIC_ST_RELOAD_R registrisse 8000000 - 1 ehk 7999999. */
    NVIC_ST_CURRENT_R = 0;          // Any write to current clears it
    NVIC_SYS_PRI3_R = (NVIC_SYS_PRI3_R & 0x1FFFFFFF) | 0x40000000; // priority 2
	NVIC_SYS_CTRL_R |= 0x02;        // Sleepexit on bitt 1 ehk 0x02
    NVIC_ST_CTRL_R = 0x03;          // Enable SysTick with PIOSC divided by 4 and interrupts, CLK_SRC bit 2 is 0
}

/*
    \brief Delays approximately 2s.
    \param None
    \return None
    \note Assumes 16 MHz clock
*/
void Delay2s(void) {
    for (volatile uint32_t i = 3200000; i > 0; i--) {}
}

/*
    \brief Interrupt handler which is called every 2s.
    \param None
    \return None
    \note Puts uC into sleep mode after execution.
*/
void SysTickHandler(void) {
    GetTemp();
}
