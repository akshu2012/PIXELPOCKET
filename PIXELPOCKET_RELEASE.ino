
#include <Arduino.h>
#include <U8g2lib.h>
#include <SPI.h>

// ========================================
// PIXELPOCKET - ESP32 RETRO GAME CONSOLE
// OLED: SSD1306 128x64 SPI
// ========================================

// OLED connections
#define OLED_CS    5
#define OLED_DC    16
#define OLED_RESET 17

// One-button connection
#define BUTTON_PIN 27

// ESP32 hardware SPI:
// SCK  = GPIO 18
// MOSI = GPIO 23

U8G2_SSD1306_128X64_NONAME_F_4W_HW_SPI display(
  U8G2_R0,
  OLED_CS,
  OLED_DC,
  OLED_RESET
);

// Button timing
const unsigned long DOUBLE_TIME = 280;
const unsigned long HOLD_TIME = 800;

bool buttonWasDown = false;
bool pendingClick = false;
bool longPressHandled = false;

unsigned long pressStart = 0;
unsigned long clickTime = 0;

// Game states
enum ScreenState {
  STARTUP,
  MENU,
  PLAYING,
  GAME_OVER
};

ScreenState screenState = STARTUP;

// Games
enum GameType {
  SNAKE,
  PONG,
  SPACE_SHOOTER,
  PIXEL_JUMP
};

GameType selectedGame = SNAKE;

// Game variables
unsigned long lastFrame = 0;
unsigned long lastGameTick = 0;
int score = 0;

const char* gameNames[] = {
  "SNAKE",
  "PONG",
  "SPACE SHOOTER",
  "PIXEL JUMP"
};

const int GAME_COUNT = 4;

// ========================================
// SNAKE VARIABLES
// ========================================

const int CELL = 8;
const int GRID_W = 15;
const int GRID_H = 6;

int snakeX[90];
int snakeY[90];
int snakeLength = 3;

int snakeDirection = 1;
int foodX = 8;
int foodY = 3;

// ========================================
// PONG VARIABLES
// ========================================

float ballX = 60;
float ballY = 30;
float ballVX = 1.5;
float ballVY = 1.5;

float paddleX = 48;
float paddleDirection = 1;

// ========================================
// SPACE SHOOTER VARIABLES
// ========================================

float shipX = 60;
float enemyX = 60;
float enemyY = 15;

float bulletX = -1;
float bulletY = -1;

float enemyDirection = 1;

// ========================================
// PIXEL JUMP VARIABLES
// ========================================

float playerY = 48;
float playerVelocity = 0;

float obstacleX = 125;
bool jumping = false;

// ========================================
// BUTTON SYSTEM
// ========================================

void buttonShortClick();
void buttonDoubleClick();
void buttonLongPress();

void readButton() {

  bool down = digitalRead(BUTTON_PIN) == LOW;
  unsigned long now = millis();

  if (down && !buttonWasDown) {
    buttonWasDown = true;
    pressStart = now;
    longPressHandled = false;
  }

  if (down && buttonWasDown && !longPressHandled) {

    if (now - pressStart >= HOLD_TIME) {
      longPressHandled = true;
      pendingClick = false;
      buttonLongPress();
    }
  }

  if (!down && buttonWasDown) {

    buttonWasDown = false;

    if (!longPressHandled) {

      if (pendingClick &&
          now - clickTime <= DOUBLE_TIME) {

        pendingClick = false;
        buttonDoubleClick();

      } else {

        pendingClick = true;
        clickTime = now;

      }
    }
  }

  if (pendingClick &&
      now - clickTime > DOUBLE_TIME) {

    pendingClick = false;
    buttonShortClick();
  }
}

// ========================================
// BUTTON ACTIONS
// ========================================

void buttonShortClick() {

  if (screenState == MENU) {

    selectedGame = (GameType)(
      (selectedGame + 1) % GAME_COUNT
    );

  }

  else if (screenState == PLAYING) {

    switch (selectedGame) {

      case SNAKE:
        snakeDirection = (snakeDirection + 1) % 4;
        break;

      case PONG:
        paddleDirection *= -1;
        break;

      case SPACE_SHOOTER:
        if (bulletY < 0) {
          bulletX = shipX + 3;
          bulletY = 49;
        }
        break;

      case PIXEL_JUMP:
        if (!jumping) {
          playerVelocity = -5.5;
          jumping = true;
        }
        break;
    }
  }

  else if (screenState == GAME_OVER) {
    startGame();
  }
}

void buttonDoubleClick() {

  if (screenState == MENU) {
    startGame();
  }

  else if (screenState == GAME_OVER) {
    startGame();
  }
}

void buttonLongPress() {

  if (screenState == PLAYING ||
      screenState == GAME_OVER) {

    screenState = MENU;
    score = 0;
  }
}

// ========================================
// STARTUP SCREEN
// ========================================

void showStartup() {

  display.clearBuffer();

  display.setFont(u8g2_font_6x10_tf);
  display.drawFrame(7, 8, 114, 48);

  display.setFont(u8g2_font_10x20_tf);
  display.drawStr(18, 31, "PIXEL");

  display.drawStr(18, 48, "POCKET");

  display.drawBox(91, 19, 5, 5);
  display.drawBox(101, 19, 5, 5);
  display.drawBox(91, 29, 5, 5);
  display.drawBox(101, 29, 5, 5);

  display.sendBuffer();
}

// ========================================
// MENU SCREEN
// ========================================

void drawMenu() {

  display.clearBuffer();

  display.setFont(u8g2_font_6x10_tf);

  display.drawStr(3, 10, "PIXELPOCKET");
  display.drawHLine(0, 14, 128);

  display.setFont(u8g2_font_7x14_tf);

  display.drawStr(8, 30, "SELECT GAME");

  display.drawFrame(4, 36, 120, 18);

  display.drawBox(4, 36, 3, 18);

  display.drawStr(
    13,
    49,
    gameNames[selectedGame]
  );

  display.setFont(u8g2_font_5x8_tf);

  display.drawStr(3, 63, "1 CLICK: NEXT");
  display.drawStr(78, 63, "2 CLICKS: PLAY");

  display.sendBuffer();
}

// ========================================
// GAME START
// ========================================

void startGame() {

  score = 0;
  lastGameTick = millis();

  if (selectedGame == SNAKE) {

    snakeLength = 3;

    snakeX[0] = 7;
    snakeY[0] = 3;

    snakeX[1] = 6;
    snakeY[1] = 3;

    snakeX[2] = 5;
    snakeY[2] = 3;

    snakeDirection = 1;

    foodX = random(0, GRID_W);
    foodY = random(0, GRID_H);
  }

  if (selectedGame == PONG) {

    ballX = 60;
    ballY = 30;

    ballVX = 1.5;
    ballVY = 1.5;

    paddleX = 48;
    paddleDirection = 1;
  }

  if (selectedGame == SPACE_SHOOTER) {

    shipX = 60;

    enemyX = 60;
    enemyY = 15;

    bulletX = -1;
    bulletY = -1;

    enemyDirection = 1;
  }

  if (selectedGame == PIXEL_JUMP) {

    playerY = 48;
    playerVelocity = 0;

    obstacleX = 125;
    jumping = false;
  }

  screenState = PLAYING;
}

// ========================================
// GAME OVER SCREEN
// ========================================

void drawGameOver() {

  display.clearBuffer();

  display.setFont(u8g2_font_10x20_tf);
  display.drawStr(17, 23, "GAME OVER");

  display.setFont(u8g2_font_7x14_tf);

  char scoreText[24];

  sprintf(scoreText, "SCORE: %d", score);

  display.drawStr(25, 42, scoreText);

  display.setFont(u8g2_font_5x8_tf);

  display.drawStr(12, 59, "2 CLICKS: RESTART");
  display.drawStr(12, 63, "HOLD: MAIN MENU");

  display.sendBuffer();
}

// ========================================
// COMMON GAME HEADER
// ========================================

void drawGameHeader() {

  display.setFont(u8g2_font_5x8_tf);

  display.drawStr(2, 7, gameNames[selectedGame]);

  char text[20];

  sprintf(text, "SCORE %d", score);

  display.drawStr(83, 7, text);

  display.drawHLine(0, 10, 128);
}

// ========================================
// SNAKE GAME
// ========================================

void updateSnake() {

  if (millis() - lastGameTick < 180) return;

  lastGameTick = millis();

  for (int i = snakeLength - 1; i > 0; i--) {

    snakeX[i] = snakeX[i - 1];
    snakeY[i] = snakeY[i - 1];
  }

  if (snakeDirection == 0) snakeY[0]--;
  if (snakeDirection == 1) snakeX[0]++;
  if (snakeDirection == 2) snakeY[0]++;
  if (snakeDirection == 3) snakeX[0]--;

  // Wall collision

  if (snakeX[0] < 0 ||
      snakeX[0] >= GRID_W ||
      snakeY[0] < 0 ||
      snakeY[0] >= GRID_H) {

    screenState = GAME_OVER;
    return;
  }

  // Body collision

  for (int i = 1; i < snakeLength; i++) {

    if (snakeX[0] == snakeX[i] &&
        snakeY[0] == snakeY[i]) {

      screenState = GAME_OVER;
      return;
    }
  }

  // Food collision

  if (snakeX[0] == foodX &&
      snakeY[0] == foodY) {

    if (snakeLength < 89) snakeLength++;

    score += 10;

    foodX = random(0, GRID_W);
    foodY = random(0, GRID_H);
  }
}

void drawSnake() {

  display.clearBuffer();

  drawGameHeader();

  display.drawFrame(2, 12, 124, 50);

  for (int i = 0; i < snakeLength; i++) {

    display.drawBox(
      4 + snakeX[i] * CELL,
      14 + snakeY[i] * CELL,
      6,
      6
    );
  }

  display.drawBox(
    4 + foodX * CELL,
    14 + foodY * CELL,
    5,
    5
  );

  display.sendBuffer();
}

// ========================================
// PONG GAME
// ========================================

void updatePong() {

  if (millis() - lastGameTick < 20) return;

  lastGameTick = millis();

  ballX += ballVX;
  ballY += ballVY;

  paddleX += paddleDirection * 1.1;

  if (paddleX < 2) {
    paddleX = 2;
    paddleDirection = 1;
  }

  if (paddleX > 100) {
    paddleX = 100;
    paddleDirection = -1;
  }

  if (ballX <= 3 || ballX >= 124) {
    ballVX *= -1;
  }

  if (ballY <= 13) {
    ballVY *= -1;
  }

  if (ballY >= 55 &&
      ballX >= paddleX &&
      ballX <= paddleX + 26) {

    ballVY = -abs(ballVY);
    score += 1;
  }

  if (ballY > 63) {
    screenState = GAME_OVER;
  }
}

void drawPong() {

  display.clearBuffer();

  drawGameHeader();

  display.drawFrame(1, 12, 126, 51);

  display.drawDisc(
    (int)ballX,
    (int)ballY,
    2
  );

  display.drawBox(
    (int)paddleX,
    57,
    26,
    3
  );

  display.sendBuffer();
}

// ========================================
// SPACE SHOOTER
// ========================================

void updateShooter() {

  if (millis() - lastGameTick < 30) return;

  lastGameTick = millis();

  shipX += sin(millis() / 500.0) * 1.3;

  if (bulletY >= 0) {

    bulletY -= 3;

    if (bulletY < 12) {
      bulletY = -1;
    }
  }

  enemyX += enemyDirection * 1.0;

  if (enemyX < 5 || enemyX > 120) {
    enemyDirection *= -1;
    enemyY += 3;
  }

  if (bulletY >= 0 &&
      abs(bulletX - enemyX) < 8 &&
      abs(bulletY - enemyY) < 8) {

    score += 10;

    bulletY = -1;

    enemyX = random(10, 115);
    enemyY = 15;
  }

  if (enemyY > 49) {
    screenState = GAME_OVER;
  }
}

void drawShooter() {

  display.clearBuffer();

  drawGameHeader();

  display.drawFrame(1, 12, 126, 51);

  // Ship

  display.drawTriangle(
    (int)shipX + 4, 51,
    (int)shipX, 60,
    (int)shipX + 8, 60
  );

  // Enemy

  display.drawFrame(
    (int)enemyX - 4,
    (int)enemyY - 3,
    9,
    7
  );

  // Bullet

  if (bulletY >= 0) {

    display.drawVLine(
      (int)bulletX,
      (int)bulletY,
      5
    );
  }

  display.sendBuffer();
}

// ========================================
// PIXEL JUMP
// ========================================

void updateJump() {

  if (millis() - lastGameTick < 25) return;

  lastGameTick = millis();

  if (jumping) {

    playerY += playerVelocity;
    playerVelocity += 0.25;

    if (playerY >= 48) {

      playerY = 48;
      playerVelocity = 0;
      jumping = false;
    }
  }

  obstacleX -= 2;

  if (obstacleX < -8) {

    obstacleX = 128;
    score += 1;
  }

  // Collision detection

  if (obstacleX < 19 &&
      obstacleX > 4 &&
      playerY > 36) {

    screenState = GAME_OVER;
  }
}

void drawJump() {

  display.clearBuffer();

  drawGameHeader();

  display.drawHLine(0, 57, 128);

  // Player

  display.drawBox(
    10,
    (int)playerY,
    9,
    9
  );

  // Obstacle

  display.drawBox(
    (int)obstacleX,
    48,
    8,
    9
  );

  display.sendBuffer();
}

// ========================================
// GAME LOOP
// ========================================

void updateGame() {

  if (screenState != PLAYING) return;

  switch (selectedGame) {

    case SNAKE:
      updateSnake();
      drawSnake();
      break;

    case PONG:
      updatePong();
      drawPong();
      break;

    case SPACE_SHOOTER:
      updateShooter();
      drawShooter();
      break;

    case PIXEL_JUMP:
      updateJump();
      drawJump();
      break;
  }
}

// ========================================
// SETUP
// ========================================

void setup() {

  pinMode(BUTTON_PIN, INPUT_PULLUP);

  randomSeed(esp_random());

  display.begin();
  display.setContrast(220);

  screenState = STARTUP;

  showStartup();

  delay(1800);

  screenState = MENU;

  drawMenu();
}

// ========================================
// MAIN LOOP
// ========================================

void loop() {

  readButton();

  if (screenState == MENU) {

    if (millis() - lastFrame > 60) {

      lastFrame = millis();

      drawMenu();
    }
  }

  else if (screenState == PLAYING) {

    updateGame();
  }

  else if (screenState == GAME_OVER) {

    if (millis() - lastFrame > 100) {

      lastFrame = millis();

      drawGameOver();
    }
  }
}
