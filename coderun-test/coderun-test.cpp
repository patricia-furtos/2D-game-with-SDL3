#include <iostream>
#include <SDL3/SDL.h>
#include <vector>
#include <cmath>
#include <algorithm>

using namespace std;

#define PI 3.14

const int width = 800;
const int height = 800;

const float viteza = 0.1f;

constexpr int WINDOW_WIDTH{ width };
constexpr int WINDOW_HEIGHT{ height };

SDL_Window* window{ nullptr };
SDL_Renderer* renderer{ nullptr };
SDL_Event currentEvent;
SDL_Color backgroundColor{ 255, 255, 255, 255 };

bool quit{ false };
bool gameOver{ false };
bool gameWon{ false };

float mouseX{ -1.0f }, mouseY{ -1.0f };
float displayScale{ 1.0f }; //desenam pixelii 1 la 1

struct Brick {
    float x, y;
    float width;
    float height;
    int lives;
    SDL_Color color;

    void draw() {
        SDL_FRect tmpRect;
        tmpRect.x = x - width / 2.0f;
        tmpRect.y = y - height / 2.0f;
        tmpRect.w = width;
        tmpRect.h = height;

        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        SDL_RenderFillRect(renderer, &tmpRect);

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderRect(renderer, &tmpRect);
    }
};

struct Paddle {
    float x, y;
    float width;
    float height;
    float speed;
    SDL_Color color;

    void draw() {
        SDL_FRect tmpRect;
        tmpRect.x = x - width / 2.0f;
        tmpRect.y = y - height / 2.0f;
        tmpRect.w = width;
        tmpRect.h = height;

        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        SDL_RenderFillRect(renderer, &tmpRect);

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderRect(renderer, &tmpRect);
    }

    void update() {
        const bool* keys = SDL_GetKeyboardState(nullptr);

        if (keys[SDL_SCANCODE_LEFT]) {
            x -= speed;
        }
        if (keys[SDL_SCANCODE_RIGHT]) {
            x += speed;
        }

        if (x - width / 2.0f < 0) {
            x = width / 2.0f;
        }
        if (x + width / 2.0f > WINDOW_WIDTH) {
            x = WINDOW_WIDTH - width / 2.0f;
        }
    }
};

struct Ball {
    float x, y;
    float radius;
    float vX, vY;
    float speed;
    bool launched;
    SDL_Color color;

    void draw() {
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);

        for (int w = 0; w < radius * 2; w++) {
            int dy = (int)(radius - w); // distnata pe Oy fata de centrul bilei
            int dx = (int)(sqrt((radius * radius) - (dy * dy))); //pt orice dy vertical luam bucata de suprafata de pe orizontala

            SDL_RenderLine(renderer, x - dx, y + dy, x + dx, y + dy);
            //desenam cercul trasand linii orizontale
        }
    }

    void update(const Paddle& p, vector<Brick>& bricks) {
        if (!launched) {
            x = p.x;
            y = (p.y - p.height / 2.0f) - radius;
        }
        else {
            x += vX;
            y += vY;

            if (x - radius < 0) {
                x = radius;
                vX *= -1;
            }

            if (x + radius > WINDOW_WIDTH) {
                x = WINDOW_WIDTH - radius;
                vX *= -1;
            }

            if (y - radius < 0) {
                y = radius;
                vY *= -1;
            }

            if (y + radius > p.y - p.height / 2.0f &&
                y - radius < p.y + p.height / 2.0f &&
                x + radius > p.x - p.width / 2.0f &&
                x - radius < p.x + p.width / 2.0f) {

                y = p.y - p.height / 2.0f - radius - 1.0f;

                float hitPoint = x - p.x;
                float offsetMaxim = p.width / 2.0f;
                float offsetCautat = hitPoint / offsetMaxim;

                if (offsetCautat > 1.0f)
                    offsetCautat = 1.0f;
                if (offsetCautat < -1.0f)
                    offsetCautat = -1.0f;

                float gradeUnghi = offsetCautat * 80.0f;
                float gradeRadiani = gradeUnghi * (PI / (float)180.0);

                vX = speed * sin(gradeRadiani);
                vY = -speed * cos(gradeRadiani);
            }

            for (Brick& b : bricks) { // pt orice caramida
                if (x + radius > b.x - b.width / 2.0f &&
                    x - radius < b.x + b.width / 2.0f &&
                    y + radius > b.y - b.height / 2.0f &&
                    y - radius < b.y + b.height / 2.0f) {

                    b.lives--;

                    //manipulam logica pt vietile ramase 
                    //schimba culoaresau stergem
                    if (b.lives == 2) {
                        b.color = { 255, 255, 0, 255 };
                    }
                    else if (b.lives == 1) {
                        b.color = { 255, 0, 0, 255 };
                    }

                    float seSuprapunePeX = (b.width / 2.0f + radius) - abs(x - b.x);
                    float seSuprapunePeY = (b.height / 2.0f + radius) - abs(y - b.y);

                    //la coliziuni schimbam sensul
                    if (seSuprapunePeX < seSuprapunePeY)
                    {
                        vX *= -1;
                    }
                    else {
                        vY *= -1;
                    }
                    break;
                }
            }
        }
    }
};

//animatiile ca variabile globale tip structura
//le privim ca instante ale structurilor/claselor
vector<Brick> bricks;
Paddle paddle;
Ball ball;

void initPaddle() {
    paddle.width = 100.0f;
    paddle.height = 25.0f;
    paddle.x = WINDOW_WIDTH / 2.0f;
    paddle.y = WINDOW_HEIGHT - (paddle.height / 2.0f);
    paddle.speed = viteza;
    paddle.color = { 0, 0, 255, 255 };
}

void initBall() {
    ball.radius = 10.0f;
    ball.color = { 255, 165, 0, 255 };
    ball.speed = viteza;
    ball.launched = false;
    ball.vX = 0.0f;
    ball.vY = 0.0f;

    ball.x = paddle.x;
    ball.y = (paddle.y - paddle.height / 2.0f) - ball.radius;
}

void initBricks() {
    bricks.clear();

    int rows = 3;
    int cols = 17;
    float brickH = 20.0f;
    float brickW = (float)(WINDOW_WIDTH) / cols;
    float startY = 100.0f + brickH / 2.0f;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            Brick b;
            b.width = brickW;
            b.height = brickH;
            b.x = c * brickW + brickW / 2.0f;
            b.y = startY + r * brickH;

            if (r == 0) {
                b.lives = 1;
                b.color = { 255, 0, 0, 255 };
            }
            else if (r == 1) {
                b.lives = 2;
                b.color = { 255, 255, 0, 255 };
            }
            else {
                b.lives = 3;
                b.color = { 0, 255, 0, 255 };
            }

            bricks.push_back(b); //adaugam la final
        }
    }
}

//incercam sa initializam fereastra
bool initWindow() {
    bool success{ true };

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        success = false;
    }
    else {
        displayScale = SDL_GetDisplayContentScale(1);
        if (displayScale == 0.0f) displayScale = 1.0f;

        if (!SDL_CreateWindowAndRenderer("SDL Hello World Example",
            (int)(displayScale * WINDOW_WIDTH),
            (int)(displayScale * WINDOW_HEIGHT),
            0,
            &window, &renderer))
            //daca nu ne iese punem succes pe false
            success = false;
        //daca e okay setam culori, scalam
        else {
            SDL_SetRenderScale(renderer, displayScale, displayScale);
            SDL_SetRenderDrawColor(renderer, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a);
            SDL_RenderClear(renderer);
        }
    }

    return success;
}

//cand vrem sa restam animatiile
void resetGame() {
    initBricks();
    initPaddle();
    initBall();
    gameOver = false;
    gameWon = false;
}

//procesare eventuri
void processEvents() {
    while (SDL_PollEvent(&currentEvent)) {
        if (currentEvent.type == SDL_EVENT_QUIT) {
            quit = true;
        }

        if (currentEvent.type == SDL_EVENT_KEY_DOWN) {
            if (currentEvent.key.key == SDLK_SPACE) {
                if (!ball.launched && !gameOver) {
                    ball.launched = true;
                    ball.vY = -ball.speed;
                    ball.vX = 0.0f;
                }
            }
            //asta e constrangere doar cand gameul e over
            //daca nu e , nu putem sa resetam animatia
            if (currentEvent.key.key == SDLK_R) {
                if (gameOver) {
                    resetGame();
                }
            }
        }
    }
}

void update() {
    if (gameOver)
        return;

    paddle.update();
    ball.update(paddle, bricks);

    for (vector<Brick>::iterator it = bricks.begin(); it != bricks.end(); ) {
        if (it->lives <= 0) {
            it = bricks.erase(it);
        }
        else {
            ++it;
        }
    }

    if (bricks.empty()) {
        gameOver = true;
        gameWon = true;
        paddle.color = { 0, 255, 0, 255 };
    }

    if (ball.y - ball.radius > WINDOW_HEIGHT) {
        gameOver = true;
        gameWon = false;
        paddle.color = { 255, 0, 0, 255 };
    }
}

void drawFrame() {
    SDL_SetRenderDrawColor(renderer, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a);
    SDL_RenderClear(renderer);

    for (Brick& brick : bricks) {
        brick.draw();
    }

    paddle.draw();

    if (!(gameOver && gameWon)) {
        ball.draw();
    }

    SDL_RenderPresent(renderer);
}

void cleanup() {
    if (renderer) {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }

    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }

    SDL_Quit();
}

int main() {
    if (!initWindow()) {
        cout << "Failed to initialize" << endl;
        return -1;
    }

    initBricks();
    initPaddle();
    initBall();

    SDL_zero(currentEvent);

    while (!quit) {
        processEvents();
        update();
        drawFrame();
    }

    cleanup();
    return 0;
}