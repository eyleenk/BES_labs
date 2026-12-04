#include "analog_temp.h"
#include "tm4c123gh6pm.h"

void TempSensorInit(void) { 
    SYSCTL_RCGCADC_R |= 0x0001;             // 1) Activate ADC0
    SYSCTL_RCGCGPIO_R |= 0x10;              // 2) Aktiveerib Port E kella (bitt 4)
    while (!(SYSCTL_PRGPIO_R & 0x10)) {}    // 3) Ootab, kuni Port E on valmis
    GPIO_PORTE_DIR_R &= ~0x04;              // 4) Teeb PE2 sisendiks
    GPIO_PORTE_AFSEL_R |= 0x04;             // 5) Lubab PE2 alternatiivse funktsiooni         
    GPIO_PORTE_DEN_R &= ~0x04;              // 6) Keelab PE2 digitaalse input/output fn.        
    GPIO_PORTE_AMSEL_R |= 0x04;             // 7) Lubab PE2 analoog fn.

    while (!(SYSCTL_PRADC_R & 0x0001)) {}   // 8) Wait until ADC0 ready for access 
    ADC0_PC_R &= ~0xF;
    ADC0_PC_R |= 0x1;                       // 9) Configure for 125K samples/sec
    ADC0_SSPRI_R = 0x0123;                  // 10) Sequencer 3 is highest priority
    ADC0_ACTSS_R &= ~0x0008;                // 11) Disable sample sequencer 3
    ADC0_EMUX_R &= ~0xF000;                 // 12) Seq3 is software trigger
    ADC0_SSMUX3_R &= ~0x000F;
    ADC0_SSMUX3_R += 1;                     // 13) Set channel 1
    ADC0_SSCTL3_R = 0x000E;                 /* 14) Lubab järgnevad ADC bitid:
                                                -temperatuurianduri (TS0), et mõõta sisemise anduriga, mitte välist viiku kasutades
                                                -lipp IE0 annab ADCIn fn märku, et teisendamine valmis ja tulemus loetakse registrist välja
                                                -lipp END0 =1 ehk tähistab mõõtmise lõppu
                                                -lipp D0 =0 ehk ei kasutata diferentsaalmõõtmist vaid ühepoolset */
    ADC0_IM_R &= ~0x0008;                   // 15) Disable SS3 interrupts
    ADC0_ACTSS_R |= 0x0008;                 // 16) Enable sample sequencer 3
}

/*
    \brief Collects a 12 bit ADC sample from PE2.
    \param None
    \return 12 bit ADC sample
*/
uint32_t ADC0In(void) { 
    ADC0_PSSI_R = 0x0008;                       // 1) Initiate SS3
    while (!(ADC0_RIS_R & 0x08)) {}             // 2) Wait for conversion done
    uint32_t result = ADC0_SSFIFO3_R & 0xFFF;   // 3) Read result
    ADC0_ISC_R = 0x0008;                        // 4) Acknowledge completion
    return result;
}

/*
    \brief Convert analog value to Celsius.
    Function uses expression from Tiva C Series TM4C123GH6PM datasheet (p. 813).
    \param sample ADC data sample
    \return Temperature of CPU in Celsius
*/
float ConvertToCel(uint32_t sample) {
	return (147.5 - ((75 * 3.3 * sample) / 4096));
}

/*
    \brief Prints the decimal temperature through the UART in the format of 1 place after comma.
    \param None
    \return None
*/
void PrintTemp(float temperature) {
    int32_t integer = (int32_t)temperature;
    int32_t fraction = (int32_t)(temperature * 10.0f);
    fraction = fraction - (integer * 10);
    fraction *= fraction < 0 ? -1 : 1;
	UARTprintf("Temperature in C: %d.%d\n", integer, fraction);
}

void GetTemp(void) {
    GPIO_PORTF_DATA_R |= 0x02;          // paneb PF1 pordil punase LEDi sisse (0x02=> 0000 0010)
    uint32_t sample = ADC0In();         // loeb 12 bitist ADC sämplit PE2-st
    GPIO_PORTF_DATA_R &= ~0x02;         // lülitab PF1 punase LEDi välja
    GPIO_PORTF_DATA_R |= 0x08;          // lülitab PF3 rohelise LEDi sisse (0x08=> 0000 1000)
    float temp = ConvertToCel(sample);  // teisendab 12 bitise ADC sämpli ümberarvutuse Celsiuseks
    GPIO_PORTF_DATA_R &= ~0x08;         // lülitab PF3 rohelise LEDi välja
    PrintTemp(temp);                    // tagastab Celsiuse kraadid UARTi kaudu
}
