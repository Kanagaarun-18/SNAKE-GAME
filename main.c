
#include "raylib.h"
#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include <stdbool.h>

#define CELL_SIZE 30
#define CELL_COUNT 30
#define MAX_LENGTH 624
#define MAX_WALLS 25

typedef struct Snake {
    Vector2 body[MAX_LENGTH];
    int length;
    Vector2 speed;
} Snake;

typedef struct Food {
    Vector2 position;
    bool active;
    Color color;
} Food;

typedef struct Wall {
    Rectangle rect;
} Wall;

Color FadeTo(Color from, Color to, float alpha) {
    return (Color){
        (unsigned char)((1 - alpha) * from.r + alpha * to.r),
        (unsigned char)((1 - alpha) * from.g + alpha * to.g),
        (unsigned char)((1 - alpha) * from.b + alpha * to.b),
        255
    };
}

Vector2 GenerateAFoodPosition() {
    return (Vector2){
        (rand() % CELL_COUNT) * CELL_SIZE,
        (rand() % CELL_COUNT) * CELL_SIZE
    };
}

bool IsFoodOnSnake(Vector2 position, Snake *snake) {
    for (int i = 0; i < snake->length; i++) {
        if (position.x == snake->body[i].x && position.y == snake->body[i].y) {
            return true;
        }
    }
    return false;
}

bool IsFoodOnWalls(Vector2 position, Wall walls[], int wallCount) {
    for (int i = 0; i < wallCount; i++) {
        if (CheckCollisionPointRec(position, walls[i].rect)) return true;
    }
    return false;
}

Vector2 GenerateFoodPosition(Snake *snake, Wall walls[], int wallCount) {
    Vector2 position;
    do {
        position = GenerateAFoodPosition();
    } while (position.x == 0 || position.x == (CELL_COUNT - 1) * CELL_SIZE ||
             position.y == 0 || position.y == (CELL_COUNT - 1) * CELL_SIZE ||
             IsFoodOnSnake(position, snake) || IsFoodOnWalls(position, walls, wallCount));
    return position;
}

void GenerateRandomWalls(Wall walls[], int *wallCount) {
    *wallCount = (rand() % 3 + 6);

    int index = 0;
    for (int i = 0; i < *wallCount; i++) {
        int x = rand() % (CELL_COUNT - 4) + 2; 
        int y = rand() % (CELL_COUNT - 4) + 2;
        int direction = rand() % 2; // 0 = horizontal, 1 = vertical

        for (int j = 0; j < 3; j++) { 
            if (index >= MAX_WALLS) continue; 

            walls[index].rect = (Rectangle){ (x + (direction == 0 ? j : 0)) * CELL_SIZE,
                                             (y + (direction == 1 ? j : 0)) * CELL_SIZE,
                                             CELL_SIZE, CELL_SIZE };
            index++;
        }
    }
    *wallCount = index;
}


bool CheckWallCollision(Vector2 head, Wall walls[], int wallCount) {
    for (int i = 0; i < wallCount; i++) {
        if (CheckCollisionRecs((Rectangle){head.x, head.y, CELL_SIZE, CELL_SIZE}, walls[i].rect)) {
            return true;
        }
    }
    return false;
}

Vector2 GenerateFoodPos(Snake *snake) {
    Vector2 position;
    do {
        position = GenerateAFoodPosition();
    } while (position.x <= 80 || position.x >= 800 ||
             position.y <= 80 || position.y >= 800 ||
             IsFoodOnSnake(position, snake));
    return position;
}


void reset(int *score, bool *gameOver, bool *is_gold, bool *new_high, int screen_w, int screen_h, Snake *snake, Food *food, Food *bonus_food) {
    *gameOver = false;
    *score = 0;
    *is_gold = false;
    *new_high = false;
    snake->length = 1;
    snake->body[0] = (Vector2){screen_w / 2, screen_h / 2};
    snake->speed = (Vector2){CELL_SIZE, 0};
    food->position = GenerateFoodPos(snake);
    bonus_food->position = GenerateFoodPos(snake);
    bonus_food->active = false;
}

void UpdateMovement(Snake *snake) {
    if (IsKeyPressed(KEY_RIGHT) && snake->speed.x == 0)
        snake->speed = (Vector2){ CELL_SIZE, 0 };
    if (IsKeyPressed(KEY_LEFT) && snake->speed.x == 0)
        snake->speed = (Vector2){ -CELL_SIZE, 0 };
    if (IsKeyPressed(KEY_UP) && snake->speed.y == 0)
        snake->speed = (Vector2){ 0, -CELL_SIZE };
    if (IsKeyPressed(KEY_DOWN) && snake->speed.y == 0)
        snake->speed = (Vector2){ 0, CELL_SIZE };

    for (int i = snake->length; i > 0; i--) {
        snake->body[i] = snake->body[i - 1];
    }
    snake->body[0].x += snake->speed.x;
    snake->body[0].y += snake->speed.y;
}

bool CheckCollision(Snake *snake, int screen_w, int screen_h) {
    if (snake->body[0].x < 0 || snake->body[0].x >= screen_w ||
        snake->body[0].y < 0 || snake->body[0].y >= screen_h)
        return true;

    for (int i = 1; i < snake->length; i++) {
        if (snake->body[0].x == snake->body[i].x && snake->body[0].y == snake->body[i].y)
            return true;
    }
    return false;
}

int UpdateScoreAndFood(Snake *snake, Food *food, Food *bonus_food, bool *is_gold, int *score, int *cnt) {
    Music eat_bgm = LoadMusicStream("eat_bgm.wav"); 
    SetMusicVolume(eat_bgm, 0.3f);
    if (CheckCollisionRecs(
            (Rectangle){snake->body[0].x, snake->body[0].y, CELL_SIZE, CELL_SIZE},
            (Rectangle){food->position.x, food->position.y, CELL_SIZE, CELL_SIZE})) {
        food->position = GenerateFoodPos(snake);
        if (snake->length < MAX_LENGTH)
            snake->length++;
        (*score) += 5;
        (*cnt)++;
        return 1;
    }

    if (*is_gold && bonus_food->active && CheckCollisionRecs(
        (Rectangle){snake->body[0].x, snake->body[0].y, CELL_SIZE, CELL_SIZE},
        (Rectangle){bonus_food->position.x, bonus_food->position.y, CELL_SIZE, CELL_SIZE})) {
        bonus_food->position = GenerateFoodPos(snake);
        *is_gold = false;
        bonus_food->active = false;
        if (snake->length < MAX_LENGTH)
            snake->length--;
        (*score) += 10;
        (*cnt) = 0;
        return 1;
    }
    return 0;
}

void DrawSnake(Snake *snake, Texture2D headTexture, Texture2D bodyTexture) {
    for (int i = 0; i < snake->length; i++) {
        Vector2 pos = {snake->body[i].x, snake->body[i].y};
        if (i == 0) {            
            DrawTextureEx(headTexture, pos, 0.0f, 0.05f, WHITE);
        } else {
            DrawTextureEx(bodyTexture, pos, 0.0f, 0.05f, WHITE);
        }
    }
}

void play_game(int screen_w, int screen_h, bool *music_on, bool *sound_on);

int challenger_level(int screen_w, int screen_h, bool *music_on, bool *sound_on) {

    InitWindow(screen_w, screen_h, "Snake Game");
    SetExitKey(KEY_ESCAPE); 
    InitAudioDevice(); 
    Music music_bg = LoadMusicStream("bgm.wav"); 
    SetMusicVolume(music_bg, 0.3f);
    Sound eat_bgm = LoadSound("eat_bgm.wav"); 
    SetSoundVolume(eat_bgm, 0.3f);
    Sound over_bgm = LoadSound("over_bgm.wav"); 
    SetSoundVolume(over_bgm, 0.3f);
    PlayMusicStream(music_bg);
    Texture2D body_skin = LoadTexture ("snake_skin.png");
    Texture2D head_nor_skin = LoadTexture ("snake_head1.png");
    Texture2D food_normal = LoadTexture ("food.png");
    Texture2D food_bonus = LoadTexture ("bonus_food.png");
    Texture2D pause = LoadTexture ("pause.png");

    bool paused=false;

    FILE *fp;
    int highScore = 0, score = 0, cnt = 0;
    bool gameOver = false, new_high = false, is_gold = false;

    fp = fopen("ch_scores.txt", "r+");
    if (fp == NULL) {
        fp = fopen("ch_scores.txt", "w+");
        if (fp == NULL) {
            perror("Error opening file");
            return 1;
        }
        fprintf(fp, "0\n");
        fflush(fp);
    }

    if (fscanf(fp, "%d", &highScore) != 1)
        highScore = 0;

    srand(time(NULL));
    SetTargetFPS(10);

    Snake snake = { .length = 3, .speed = {CELL_SIZE, 0} };
    snake.body[0] = (Vector2){screen_w / 2, screen_h / 2};

    Wall walls[MAX_WALLS];
    int wallCount = 0;
    GenerateRandomWalls(walls, &wallCount);

    Food food = { GenerateFoodPosition(&snake, walls, wallCount), true, RED };
    Food bonus_food = { GenerateFoodPosition(&snake, walls, wallCount), false, GOLD };

    Rectangle restartBtn = {screen_w / 2 - 100, screen_h / 2 + 100, 200, 40};
    Rectangle quitBtn = {screen_w / 2 - 100, screen_h / 2 + 150, 200, 40};
    Rectangle pause_btn = {screen_w - 90, 15 , 75, 75};



    while (!WindowShouldClose()) {
        UpdateMusicStream(music_bg);
        Vector2 mouse = GetMousePosition();

        if (*music_on) {
            SetMusicVolume(music_bg,0.6f);
        }else SetMusicVolume(music_bg, 0.0f);

        if (!gameOver && !paused) {

            gameOver = CheckWallCollision(snake.body[0], walls, wallCount) ||
                       snake.body[0].x < 0 || snake.body[0].x >= screen_w ||
                       snake.body[0].y < 0 || snake.body[0].y >= screen_h;
            if (*sound_on && gameOver) {
                PauseMusicStream(music_bg);
                SetSoundVolume(over_bgm,0.6f);
                PlaySound(over_bgm);
                ResumeMusicStream(music_bg);
            }else SetSoundVolume(over_bgm, 0.0f);
            

            if (cnt > 10 && score > 20 && !is_gold && rand() % 10 == 0) {
                is_gold = true;
                bonus_food.position = GenerateFoodPosition(&snake, walls, wallCount);
                bonus_food.active = true;
            }

            UpdateMovement(&snake);
            
            int eat = UpdateScoreAndFood(&snake, &food, &bonus_food, &is_gold, &score, &cnt);
            if (eat){
                if (*sound_on) {
                    PauseMusicStream(music_bg);
                    SetSoundVolume(eat_bgm,0.6f);
                    PlaySound(eat_bgm);
                    ResumeMusicStream(music_bg);
                }else SetSoundVolume(eat_bgm, 0.0f);

            }
        }

        BeginDrawing();
        ClearBackground(gameOver ? BLACK : (Color){173, 204, 96, 255});

        if (CheckCollisionPointRec((Vector2)GetMousePosition(), pause_btn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || (IsKeyPressed(KEY_P))) {
            paused = !paused;
        }

        if (paused){
            DrawRectangleRec((Rectangle){80,80,800,800},(Color){255,255,255,120});
            DrawText("GAME PAUSED",screen_w/2 - MeasureText("GAME PAUSED", 100)/2, screen_h/2-80, 100,DARKGRAY);
            DrawTexturePro(pause, (Rectangle){0,0,pause.width,pause.height},
                pause_btn, (Vector2){0,0}, 
                0.0f, WHITE);
            
        }

        if (gameOver) {

            paused = false;
            if (score > highScore) {
                new_high = true;
                highScore = score;
                rewind(fp);
                fprintf(fp, "%d", highScore);
                fflush(fp);
            }

            DrawText("Game Over", screen_w / 2 - 100, screen_h / 2 - 60, 30, WHITE);
            if (new_high)
                DrawText("New High Score!!!", screen_w / 2 - 180, screen_h / 2 - 100, 40, WHITE);

            DrawText(TextFormat("Score: %d", score), screen_w / 2 - 80, screen_h / 2 - 20, 20, WHITE);
            DrawText(TextFormat("High Score: %d", highScore), screen_w / 2 - 100, screen_h / 2 + 10, 20, WHITE);

            Vector2 mouse = GetMousePosition();
            Color base = DARKGRAY;
            Color hover = GRAY;

            DrawRectangleRec(restartBtn, CheckCollisionPointRec(mouse, restartBtn) ? hover : base);
            DrawText("Restart", restartBtn.x + 50, restartBtn.y + 10, 20, RAYWHITE);

            DrawRectangleRec(quitBtn, CheckCollisionPointRec(mouse, quitBtn) ? hover : base);
            DrawText("Quit", quitBtn.x + 70, quitBtn.y + 10, 20, RAYWHITE);

            if (CheckCollisionPointRec(mouse, restartBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                CloseAudioDevice();
                CloseWindow();
                play_game(screen_w,screen_h, music_on, sound_on);
                return 1;
            }

            if (CheckCollisionPointRec(mouse, quitBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                break;
            }

        } else if (!paused){
            DrawSnake(&snake, head_nor_skin, body_skin);

            DrawTexturePro(pause, (Rectangle){0,0,pause.width,pause.height},
                pause_btn, (Vector2){0,0}, 
                0.0f, WHITE);

            for (int i = 0; i < wallCount; i++)
                DrawRectangleRec(walls[i].rect, BLACK);


            DrawTexturePro(food_normal, (Rectangle){0,0,food_normal.width,food_normal.height},
                (Rectangle){food.position.x,food.position.y,CELL_SIZE,CELL_SIZE}, (Vector2){0,0}, 
                0.0f, WHITE);            
            if (is_gold && bonus_food.active)
                DrawTexturePro(food_bonus, (Rectangle){0,0,food_bonus.width,food_bonus.height},
                (Rectangle){bonus_food.position.x,bonus_food.position.y,CELL_SIZE,CELL_SIZE}, (Vector2){0,0}, 
                0.0f, WHITE);
            DrawText(TextFormat("Score: %d", score), 10, 10, 20, BLACK);
            DrawText(TextFormat("High Score: %d", highScore), 10, 40, 20, BLACK);
        }

        EndDrawing();
    }

    UnloadTexture(head_nor_skin);
    UnloadTexture(body_skin);
    UnloadTexture(food_normal);
    UnloadTexture(food_bonus);
    UnloadTexture(pause);
    StopMusicStream(music_bg);
    UnloadMusicStream(music_bg);
    UnloadSound(eat_bgm);
    UnloadSound(over_bgm);
    CloseAudioDevice();
    fclose(fp);
    return 0;
}

int basic_level(int screen_w, int screen_h, bool *music_on, bool *sound_on) {

    InitWindow(screen_w, screen_h, "Snake Game");
    SetExitKey(KEY_ESCAPE); 
    InitAudioDevice(); 
    Music music_bg = LoadMusicStream("bgm.wav"); 
    SetMusicVolume(music_bg, 0.3f);
    Sound eat_bgm = LoadSound("eat_bgm.wav"); 
    SetSoundVolume(eat_bgm, 0.3f);
    Sound over_bgm = LoadSound("over_bgm.wav"); 
    SetSoundVolume(over_bgm, 0.3f);
    PlayMusicStream(music_bg);
    Texture2D body_skin = LoadTexture ("snake_skin.png");
    Texture2D head_nor_skin = LoadTexture ("snake_head1.png");
    Texture2D food_normal = LoadTexture ("food.png");
    Texture2D food_bonus = LoadTexture ("bonus_food.png");
    Texture2D pause = LoadTexture ("pause.png");

    bool paused= false;


    FILE *fp;
    int highScore = 0, score = 0, cnt = 0;
    bool gameOver = false, new_high = false, is_gold = false;

    fp = fopen("bas_scores.txt", "r+");
    if (fp == NULL) {
        fp = fopen("bas_scores.txt", "w+");
        if (fp == NULL) {
            perror("Error opening file");
            return 1;
        }
        fprintf(fp, "0\n");
        fflush(fp);
    }

    if (fscanf(fp, "%d", &highScore) != 1)
        highScore = 0;

    srand(time(NULL));
    SetTargetFPS(10);

    Snake snake = { .length = 3, .speed = {CELL_SIZE, 0}};
    snake.body[0] = (Vector2){screen_w / 2, screen_h / 2};

    Food food = { GenerateFoodPos(&snake), true, RED };
    Food bonus_food = { GenerateFoodPos(&snake), false, WHITE };

    Rectangle restartBtn = {screen_w / 2 - 100, screen_h / 2 + 100, 200, 40};
    Rectangle quitBtn = {screen_w / 2 - 100, screen_h / 2 + 150, 200, 40};
    Rectangle pause_btn = {screen_w - 90, 15 , 75, 75};


    while (!WindowShouldClose()) {
        UpdateMusicStream(music_bg);
        Vector2 mouse = GetMousePosition();

        if (*music_on) {
            SetMusicVolume(music_bg,0.6f);
        }else SetMusicVolume(music_bg, 0.0f);


        if (!gameOver && !paused) {

            gameOver = CheckCollision(&snake, screen_w, screen_h);
            if (gameOver && *sound_on) {
                PauseMusicStream(music_bg);
                SetSoundVolume(over_bgm,0.6f);
                PlaySound(over_bgm);
                ResumeMusicStream(music_bg);
            }else SetSoundVolume(over_bgm, 0.0f);

            if (cnt > 10 && score > 20 && !is_gold) {
                if (rand() % 10 == 0) {
                    is_gold = true;
                    bonus_food.position = GenerateFoodPos(&snake);
                    bonus_food.active = true;
                }
            } else if (score == 20 && !bonus_food.active) {
                is_gold = true;
                bonus_food.position = GenerateFoodPos(&snake);
                bonus_food.active = true;
            }

            UpdateMovement(&snake);
            
            int eat = UpdateScoreAndFood(&snake, &food, &bonus_food, &is_gold, &score, &cnt);
            if (eat){
                if (*sound_on) {
                    PauseMusicStream(music_bg);
                    SetSoundVolume(eat_bgm,0.6f);
                    PlaySound(eat_bgm);
                    ResumeMusicStream(music_bg);
                }else SetSoundVolume(eat_bgm, 0.0f);

            }
        }

        BeginDrawing();
        ClearBackground(gameOver ? BLACK : (Color){173, 204, 96, 255});
        if (CheckCollisionPointRec((Vector2)GetMousePosition(), pause_btn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || (IsKeyPressed(KEY_P))) {
            paused = !paused;
        }

        if (paused){
            DrawRectangleRec((Rectangle){80,80,800,800},(Color){255,255,255,120});
            DrawText("GAME PAUSED",screen_w/2 - MeasureText("GAME PAUSED", 100)/2, screen_h/2-80, 100,DARKGRAY);
            DrawTexturePro(pause, (Rectangle){0,0,pause.width,pause.height},
                pause_btn, (Vector2){0,0}, 
                0.0f, WHITE);
            
        }

        if (gameOver) {
            paused = false;
            if (score > highScore) {
                new_high = true;
                highScore = score;
                rewind(fp);
                fprintf(fp, "%d", highScore);
                fflush(fp);
            }

            DrawText("Game Over", screen_w / 2 - 100, screen_h / 2 - 60, 30, WHITE);
            if (new_high)
                DrawText("New High Score!!!", screen_w / 2 - 180, screen_h / 2 - 100, 40, WHITE);

            DrawText(TextFormat("Score: %d", score), screen_w / 2 - 80, screen_h / 2 - 20, 20, WHITE);
            DrawText(TextFormat("High Score: %d", highScore), screen_w / 2 - 100, screen_h / 2 + 10, 20, WHITE);

            Vector2 mouse = GetMousePosition();
            Color base = DARKGRAY;
            Color hover = GRAY;

            DrawRectangleRec(restartBtn, CheckCollisionPointRec(mouse, restartBtn) ? hover : base);
            DrawText("Restart", restartBtn.x + 50, restartBtn.y + 10, 20, RAYWHITE);

            DrawRectangleRec(quitBtn, CheckCollisionPointRec(mouse, quitBtn) ? hover : base);
            DrawText("Quit", quitBtn.x + 70, quitBtn.y + 10, 20, RAYWHITE);

            if (CheckCollisionPointRec(mouse, restartBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                CloseAudioDevice();
                CloseWindow();
                play_game(screen_w,screen_h, music_on, sound_on);
                return 1;
            }

            if (CheckCollisionPointRec(mouse, quitBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                break;
            }
        } else if (!paused){
            DrawSnake(&snake, head_nor_skin, body_skin);

            DrawTexturePro(pause, (Rectangle){0,0,pause.width,pause.height},
                pause_btn, (Vector2){0,0}, 
                0.0f, WHITE);

            DrawTexturePro(food_normal, (Rectangle){0,0,food_normal.width,food_normal.height},
                (Rectangle){food.position.x,food.position.y,CELL_SIZE,CELL_SIZE}, (Vector2){0,0}, 
                0.0f, WHITE);
            if (is_gold && bonus_food.active)
                DrawTexturePro(food_bonus, (Rectangle){0,0,food_bonus.width,food_bonus.height},
                (Rectangle){bonus_food.position.x,bonus_food.position.y,CELL_SIZE,CELL_SIZE}, (Vector2){0,0}, 
                0.0f, WHITE);
            DrawText(TextFormat("Score: %d", score), 10, 10, 20, DARKGRAY);
            DrawText(TextFormat("High Score: %d", highScore), 10, 40, 20, DARKGRAY);
        }

        EndDrawing();
    }

    UnloadTexture(body_skin);
    UnloadTexture(head_nor_skin);
    UnloadTexture(food_normal);
    UnloadTexture(food_bonus);
    UnloadTexture(pause);
    StopMusicStream(music_bg);
    UnloadMusicStream(music_bg);
    UnloadSound(eat_bgm);
    UnloadSound(over_bgm);
    CloseAudioDevice();
    fclose(fp);
    return 0;
}

void menu_button(int screen_w, int screen_h, bool *music_on, bool *sound_on) {
    void StartScreen(int screen_w, int screen_h, bool *music_on, bool *sound_on);
    InitWindow(screen_w, screen_h, "Snake Game");
    SetExitKey(KEY_ESCAPE); 
    InitAudioDevice(); 
    Music music_bg = LoadMusicStream("bgm.wav"); 
    SetMusicVolume(music_bg, 0.3f);
    PlayMusicStream(music_bg);
    SetTargetFPS(60);

    Texture2D music = LoadTexture("music.png");
    Texture2D sound = LoadTexture("sound.png");
    Texture2D no_music = LoadTexture("no_music.png");
    Texture2D no_sound = LoadTexture("no_sound.png");

    Rectangle music_btn = {screen_w / 2 - 300, screen_h / 2 + 100, 200, 50};
    Rectangle sound_btn = {screen_w / 2 + 100, screen_h / 2 + 100, 200, 50};
    
    Rectangle music_icon = {screen_w / 2 - 350, screen_h / 2 - 150, 300, 300};
    Rectangle sound_icon = {screen_w / 2 + 50, screen_h / 2 - 150, 300, 300};
    Rectangle back_btn = {screen_w / 2 - 150, screen_h / 2 + 350, 300, 60};

    while (!WindowShouldClose()) {
        UpdateMusicStream(music_bg);
        Vector2 mouse = GetMousePosition();

        if (*music_on) {
            SetMusicVolume(music_bg,0.6f);
        }else SetMusicVolume(music_bg, 0.0f);

        BeginDrawing();
        ClearBackground((Color){173, 204, 96, 255});
        DrawText("MENU OPTIONS", screen_w / 2 - MeasureText("MENU OPTIONS", 90) / 2, 100, 90, DARKGREEN);

        Color base = DARKGRAY;
        Color hover = GRAY;

        DrawRectangleRec(back_btn, CheckCollisionPointRec(mouse, back_btn) ? hover : base);
        DrawText("BACK", back_btn.x + back_btn.width/2 - MeasureText("BACK",30)/2, back_btn.y + 15, 30, RAYWHITE);

        if (CheckCollisionPointRec(mouse, back_btn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            CloseAudioDevice();
            CloseWindow();
            StartScreen(screen_w, screen_h,music_on,sound_on);
            return;
        }

        if (CheckCollisionPointRec(mouse, music_btn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) 
            *music_on = !(*music_on);
        
        if (CheckCollisionPointRec(mouse, sound_btn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) 
            *sound_on = !(*sound_on);  

        if (*music_on) {
            DrawTexturePro(music, (Rectangle){0, 0, music.width, music.height}, music_icon, (Vector2){0,0}, 0.0f, WHITE);
            DrawRectangleRec(music_btn, CheckCollisionPointRec(mouse, music_btn) ? hover : base);
            DrawText("MUSIC", music_btn.x + music_btn.width/2 - MeasureText("MUSIC",30)/2, music_btn.y + 10, 30, RAYWHITE);
        }
        else {
            DrawTexturePro(no_music, (Rectangle){0, 0, no_music.width, no_music.height}, music_icon, (Vector2){0,0}, 0.0f, WHITE);
            DrawRectangleRec(music_btn, CheckCollisionPointRec(mouse, music_btn) ? hover : base);
            DrawText("NO MUSIC", music_btn.x + music_btn.width/2 - MeasureText("NO MUSIC",30)/2, music_btn.y + 10, 30, RAYWHITE);
        }

        if (*sound_on) {
            DrawTexturePro(sound, (Rectangle){0, 0, sound.width, sound.height}, sound_icon, (Vector2){0,0}, 0.0f, WHITE);
            DrawRectangleRec(sound_btn, CheckCollisionPointRec(mouse, sound_btn) ? hover : base);
            DrawText("SOUND", sound_btn.x + sound_btn.width/2 - MeasureText("SOUND",30)/2, sound_btn.y + 10, 30, RAYWHITE);
        }
        else {
            DrawTexturePro(no_sound, (Rectangle){0, 0, no_sound.width, no_sound.height}, sound_icon, (Vector2){0,0}, 0.0f, WHITE);
            DrawRectangleRec(sound_btn, CheckCollisionPointRec(mouse, sound_btn) ? hover : base);
            DrawText("NO SOUND", sound_btn.x + sound_btn.width/2 - MeasureText("NO SOUND",30)/2, sound_btn.y + 10, 30, RAYWHITE);
        }

        
        EndDrawing();
    }

    UnloadTexture(sound);
    UnloadTexture(music);
    UnloadTexture(no_music);
    UnloadTexture(no_sound);

    StopMusicStream(music_bg);
    UnloadMusicStream(music_bg);
    CloseAudioDevice();

    CloseWindow();
}


void play_game(int screen_w, int screen_h, bool *music_on, bool *sound_on){
    void StartScreen(int screen_w, int screen_h, bool *music_on, bool *sound_on);
    InitWindow(screen_w, screen_h, "Snake Game");
    SetExitKey(KEY_ESCAPE); 
    InitAudioDevice(); 
    Music music_bg = LoadMusicStream("bgm.wav"); 
    SetMusicVolume(music_bg, 0.3f);
    PlayMusicStream(music_bg);
    SetTargetFPS(60);

    Rectangle basicBtn = {screen_w / 2 - 150, screen_h / 2, 300, 50};
    Rectangle challengerBtn = {screen_w / 2 - 150, screen_h / 2 + 100, 300, 50};
    Rectangle back_btn = {screen_w / 2 - 150, screen_h / 2 + 350, 300, 60};



    while (!WindowShouldClose()) {
        UpdateMusicStream(music_bg);
        Vector2 mouse = GetMousePosition();

        if (*music_on) {
            SetMusicVolume(music_bg,0.6f);
        }else SetMusicVolume(music_bg, 0.0f);

        BeginDrawing();
        ClearBackground((Color){173, 204, 96, 255});
        DrawText("CHOOSE LEVEL", screen_w / 2 - MeasureText("CHOOSE LEVEL", 90) / 2, 100, 90, DARKGREEN);

        Color base = DARKGRAY;
        Color hover = GRAY;

        DrawRectangleRec(back_btn, CheckCollisionPointRec(mouse, back_btn) ? hover : base);
        DrawText("BACK", back_btn.x + back_btn.width/2 - MeasureText("BACK",30)/2, back_btn.y + 15, 30, RAYWHITE);

        if (CheckCollisionPointRec(mouse, back_btn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            CloseAudioDevice();
            CloseWindow();
            StartScreen(screen_w, screen_h,music_on,sound_on);
            return;
        }

        DrawRectangleRec(basicBtn, CheckCollisionPointRec(mouse, basicBtn) ? hover : base);
        DrawText("Basic Level", basicBtn.x + 65, basicBtn.y + 10, 30, RAYWHITE);

        DrawRectangleRec(challengerBtn, CheckCollisionPointRec(mouse, challengerBtn) ? hover : base);
        DrawText("Challenger Level", challengerBtn.x +15, challengerBtn.y + 10, 30, RAYWHITE);

        if (CheckCollisionPointRec(mouse, basicBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            CloseAudioDevice();
            CloseWindow();
            basic_level(screen_w, screen_h,music_on,sound_on);
            return;
        }

        if (CheckCollisionPointRec(mouse, challengerBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            CloseAudioDevice();
            CloseWindow();
            challenger_level(screen_w, screen_h, music_on, sound_on);
            return;
        }

        EndDrawing();
    }

    StopMusicStream(music_bg);
    UnloadMusicStream(music_bg);
    CloseAudioDevice();
    CloseWindow();
}

void StartScreen(int screen_w, int screen_h, bool *music_on, bool *sound_on) {
    InitWindow(screen_w, screen_h, "Snake Game");
    SetExitKey(KEY_ESCAPE); 
    InitAudioDevice(); 
    Texture2D bg = LoadTexture("sg_logo.png");
    Music music_bg = LoadMusicStream("bgm.wav"); 
    SetMusicVolume(music_bg, 0.3f);
    PlayMusicStream(music_bg);
    SetTargetFPS(60);

    Rectangle playBtn = {screen_w / 2 - 100, screen_h / 2 + 150, 200, 50};
    Rectangle menuBtn = {screen_w / 2 - 100, screen_h / 2 + 250, 200, 50};

    while (!WindowShouldClose()) {

        UpdateMusicStream(music_bg);
        Vector2 mouse = GetMousePosition();

        if (*music_on) {
            SetMusicVolume(music_bg,0.6f);
        }else SetMusicVolume(music_bg, 0.0f);

        BeginDrawing();
        ClearBackground((Color){173, 204, 96, 255});
        DrawTexturePro(bg, (Rectangle){0, 0, bg.height, bg.width}, (Rectangle){0, 0, screen_w, screen_h}, (Vector2){0, 0}, 0.0f, WHITE);
        DrawText("SNAKE GAME", screen_w / 2 - MeasureText("SNAKE GAME", 90) / 2, 335, 90, DARKGREEN);

        Color base = DARKGREEN;
        Color hover = GREEN;

        DrawRectangleRec(playBtn, CheckCollisionPointRec(mouse, playBtn) ? hover : base);
        DrawText("Play", playBtn.x + 65, playBtn.y + 10, 30, RAYWHITE);

        DrawRectangleRec(menuBtn, CheckCollisionPointRec(mouse, menuBtn) ? hover : base);
        DrawText("Menu", menuBtn.x + 55, menuBtn.y + 10, 30, RAYWHITE);

        if (CheckCollisionPointRec(mouse, playBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            CloseAudioDevice();
            CloseWindow();
            play_game(screen_w, screen_h, music_on, sound_on);
            return;
        } 
        else if (CheckCollisionPointRec(mouse, menuBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            CloseAudioDevice();
            CloseWindow();
            menu_button(screen_w, screen_h, music_on, sound_on);
            return;
        }

        EndDrawing();
    }

    StopMusicStream(music_bg);
    UnloadMusicStream(music_bg);
    UnloadTexture(bg);
    CloseAudioDevice();
    CloseWindow();
}

int start(bool *music_on,bool *sound_on) {
    int screen_w = CELL_COUNT * CELL_SIZE + 60;
    int screen_h = CELL_COUNT * CELL_SIZE + 60;
    StartScreen(screen_w, screen_h, music_on, sound_on);
    return 0;
}

int main() {
    bool music_on = true, sound_on = true;
    return start(&music_on, &sound_on);
}
