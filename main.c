#include <stdint.h>
#include <stdbool.h>
#include "tm4c123gh6pm.h"

#include "i2c_helper.h"
#include "ssd1306.h"
#include "game_logic.h"

/*
    \brief Initialisation of the PF0, PF3 and PF4 of the Port F.
    \param None
    \return None
    \note Remember to unlock PortF to make changes.
*/
void PortFInit(void) {
    SYSCTL_RCGCGPIO_R |= 0x20;                 // lülitab port F'l tööle kella
    while ((SYSCTL_PRGPIO_R & 0x20) == 0) {};  // ootab port F töövalmidust
    
    GPIO_PORTF_LOCK_R = 0x4C4F434B;            // unlockib port F, et teha muutusi
    GPIO_PORTF_CR_R |= 0x19;                   // lubab muuta PF0, PF3 ja PF4

    GPIO_PORTF_AMSEL_R &= ~0x19;               // keelab PF0, PF3 ja PF4 analoogfunktsioonid ()
    GPIO_PORTF_PCTL_R &= ~0x000FF00F;          // määrab PF0, PF3 ja PF4 I/O digitaalseteks
    GPIO_PORTF_DIR_R |= 0x08;                  // määrab PF3 (roheline LED) väljundiks
    GPIO_PORTF_DIR_R &= ~0x11;                 // määrab PF0 ja PF4 (SW1 ja SW2) sisenditeks
    GPIO_PORTF_AFSEL_R &= ~0x19;               // keelab PF0, PF3 ja PF4 alternatiivsed funktsioonid
    GPIO_PORTF_PUR_R |= 0x11;                  // lülitab PF0 ja PF4 sisendite pull-up takistid
    GPIO_PORTF_DEN_R |= 0x19;                  // lubab PF0, PF3 ja PF4 digitaalseks sisendiks/väljundiks
}

/* 
    \brief Subroutine initializes SysTick periodic interrupts.
    \param None
    \return None
    \note RELOAD should be 0, priority is 0, enable with core clock and interrupts.
*/
void SysTickInit(void) { //systicki interrupt heli jaoks
    NVIC_ST_CTRL_R = 0;                               // keelab SysTick'i seadistuse ajaks
    NVIC_ST_RELOAD_R = 0;                             // heli by default 0 ehk väljas
    NVIC_ST_CURRENT_R = 0;                            // nullib SysTick'i loenduri
    NVIC_SYS_PRI3_R = (NVIC_SYS_PRI3_R & 0x00FFFFFF); // määrab SysTick'i katkestuse prioriteediks 0 ehk kõrgeimaks
    NVIC_ST_CTRL_R = 0x07;                            // lülitab SysTick'i uuesti sisse koos kellaga ja katkestustega
}

int main(void) {
    PortFInit();   // SW1 and SW2 switch, PF3 Green LED + connected Buzzer
    SysTickInit();
    I2C3Config();
    SSD1306DisplayInit();
    GameLoop();
}
