
# Snake Game – C with Raylib Library

A classic Snake game built in C using the [raylib](https://www.raylib.com/) library. It includes sound effects, music, bonus food, and a pause menu for a fun and interactive experience!

## Features

- Classic snake movement and growth
- Game Over screen with high score tracking
- Bonus Food after reaching a score milestone
- Background music and sound effects (eating, game over)
- Pause and resume feature
- Basic and Challenger levels 
- Mouse + Keyboard input (click button or 'P' key to toggle)

---

## Technologies

- Language: C  
- Graphics & Audio: raylib library (https://www.raylib.com/)  
- Compiler: GCC or compatible C compiler

---
## Prerequisites:

- GCC (MinGW-w64) installed and added to your PATH.
- raylib library installed (version 4.0 or above recommended)
- Audio files: `bgm.wav`, `eat_bgm.wav`, `over_bgm.wav`
- Texture files: `snake_head1.png`, `snake_skin.png`, `food.png`, `bonus_food.png`, `pause.png`

> Important: All resources (music, textures) must be in the same directory as the compiled executable or handled via full paths.

---

## Folder Contents

├── main.c
├── bgm.wav
├── eat_bgm.wav
├── over_bgm.wav
├── snake_head1.png
├── snake_skin.png
├── music.png
├── no_music.png
├── sound.png
├── no_sound.png
├── sg_logo.png
├── food.png
├── bonus_food.png
├── pause.png
├── bas_scores.txt
└── ch_scores.txt

---

## How to Run

    
1. Compile:
 	gcc main.c -o snake_game -I <raylib include path> -L <raylib library path> -lraylib -lopengl32 -lgdi32 -lwinmm -mwindows -ldsound   

2. Run Game:
    ./snake_game


---

## Gameplay Instructions

- Use Arrow Keys to move the snake.
- Eat food to grow and increase your score.
- Avoid colliding with walls or the snake body.
- Pause the game using the "P key" or by clicking the pause icon.

---
## License

This project is for educational and non-commercial use. 