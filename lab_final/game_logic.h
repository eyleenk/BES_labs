#ifndef GAME_LOGIC_H
#define GAME_LOGIC_H

#include <stdint.h>
#include <stdbool.h>

/*
    \brief Structure representing a single falling ball on the screen.
*/
typedef struct { //loodud uued andmetüübid
    uint8_t col;    // x-koordinaat ehk veerg (0 kuni GROUND_COL)
    uint8_t page;   // y koordinaat ehk rida (0 kuni 7)
    uint8_t speed;  // kiirus ehk mitu korda sekundis pall liigub ühe rea võrra allapoole (paremale)
} Ball_t;

/*
    \brief Runs the main game loop for catching falling balls.
    \param None
    \return None
*/
void GameLoop(void);

#endif /* GAME_LOGIC_H */