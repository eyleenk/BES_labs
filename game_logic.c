#include "game_logic.h"
#include "i2c_helper.h"
#include "ssd1306.h"
#include "tm4c123gh6pm.h"
#include "ustdlib.h"

#define GAME_SEED 232487 // Tudengikood

#define DELAY 500

#define PF0 0x01
#define PF3 0x08
#define PF4 0x10

/*
    \brief Debounce switches with a short delay.
    \param None
    \return None
*/
void Debounce(void) {
    for (volatile uint32_t i = DELAY; i > 0; i--) {}
}

/*
    \brief Gives a random usigned number in the range.
    \param max Maximum number that can be returned (included)
    \param min Minimum number that can be returned (included)
    \return Random number in the range including both lower and upper limits
*/
uint8_t RandInRange(uint8_t max, uint8_t min) {
    int rand = urand(); 
    rand *= rand < 0 ? -1 : 1;
    return rand % (max + 1 - min) + min;
}

/*
    \brief SysTick interrupt handler that makes the buzzer pin PF3 output sound.
    \param None
    \return None
    \note To disable handler set RELOAD to 0.
*/
void SysTickHandler(void) { //käivitab systicki kui pall korvis ja lülitab buzzeri + LED sisse
    static uint8_t ticks = 0; 
    if (ticks < 60) { //60 = piiksu kestus ehk 60 millisekundit
        GPIO_PORTF_DATA_R ^= PF3; // loeb heli katkestuste arvu ning kui ticks on väiksem kui 60, siis lülitab PF3 sisse/välja + LED põlema
        ticks++;
    } else {
        ticks = 0;
        GPIO_PORTF_DATA_R &= ~PF3; // nullib loenduri, lülitab buzzeri + LED välja ja peatab katkestused
        NVIC_ST_RELOAD_R = 0; 
    }

}

void GameLoop(void) {
    usrand(GAME_SEED); // Sets the random seed
    //massiiv
    uint8_t col[3] = {0, 0, 0}; // pallide asukoht x teljel 3 = mitu palli korraga ekraanil 
    uint8_t page[3] = {RandInRange(1, 0), RandInRange(4, 2), RandInRange(7, 5)}; // pallide asukoht y teljel; 3 erinevat rida, kujul suurim arv ja väiksem lubatud rand arv
    uint8_t speed[3] = {RandInRange(3, 1), RandInRange(3, 1), RandInRange(3, 1)}; // pallide kiirus ehk mitu korda sekundis pall liigub ühe rea võrra ekraanil "paremale"
    uint8_t basket = 3, score = 0; // korvi asukoht (read 0 - 7) ja skoor
    bool sw1_old = false, sw2_old = false; // nuppude eelmised olekud

    while (true) {
        bool sw1 = !(GPIO_PORTF_DATA_R & PF4), sw2 = !(GPIO_PORTF_DATA_R & PF0); // nuppude olekud
        if (sw1 && !sw1_old && basket < 7) { Debounce(); basket++; } // kui SW1 vajutatud ja pole alumises servas, siis liigutab korvi alla
        if (sw2 && !sw2_old && basket > 0) { Debounce(); basket--; } // kui SW2 vajutatud ja poleülemises servas, siis liigutab korvi üles
        sw1_old = sw1; sw2_old = sw2; // salvestab nuppude olekud

        SSD1306DisplayClear(); // puhastab ekraani
        SSD1306DrawVLine(98, 0, 63, true); // joonistab vertikaalse joone paremale servale koordinaatidele x=98, y1=0, y2=63
        char s[3] = {score/10 + '0', score%10 + '0', 0}; // teisendab skoori ASCII väärtusest stringiks
        SSD1306SetCursor(106, 0); SSD1306DrawStr(s); // joonistab skoori paremasse ülanurka (muutuja s) koordinaatidele x=106, y=0 
        SSD1306SetCursor(90, basket); SSD1306DrawStr("]"); // joonistab korvi koordinaatidele x=90, y=basket ehk võtab basketi hetkeväärtuse asukohana

        for (uint8_t i = 0; i < 3; i++) { //oleku uuendamine - kordab sama iga lumehelbe jaoks
            col[i] += speed[i]; 
            if (col[i] >= 87 && col[i] <= 92 && page[i] == basket) { // kontrollib, kas pall on korvis
                if (score < 99) score++;                             // kui skoor on väiksem, kui 99, suurendab skoori, kui pall korvis
                NVIC_ST_RELOAD_R = 40000 - 1;                        //käivitab systickiga buzzeri ja LEDi põlemise, kui pall korvis 🎉 🥳 👏
                col[i] = 0; speed[i] = RandInRange(3, 1);            //paneb palli tagasi alguspunkti ja valib uue kiiruse 1-3
                do { page[i] = RandInRange(7, 0); } while (page[i] == page[(i + 1) % 3] || page[i] == page[(i + 2) % 3]); //paneb palli suvalisele reale, mis pole teise palli reaga sama
            } else if (col[i] >= 93) col[i] = 0;                     // kui pall jõuab jooneni, siis paneb palli tagasi alguspunkti samasse kohta

            SSD1306SetCursor(col[i], page[i]); SSD1306DrawChar('*');  // kuvab palli
        }     
        SSD1306DisplayUpdate(); //uuendab ekraani
    }
}