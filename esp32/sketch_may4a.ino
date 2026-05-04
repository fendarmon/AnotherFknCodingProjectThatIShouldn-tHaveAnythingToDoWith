#include <SPI.h>
#include <BluetoothSerial.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <XPT2046_Touchscreen.h>

// -------------------- PINS --------------------
#define TFT_CS   15
#define TFT_DC   2
#define TFT_RST  4

#define TOUCH_CS 5
#define TOUCH_IRQ 27

// -------------------- OBJECTS --------------------
Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);
XPT2046_Touchscreen ts(TOUCH_CS, TOUCH_IRQ);
BluetoothSerial SerialBT;

// -------------------- GAME --------------------
char board[3][3];
char currentPlayer = 'X';

// -------------------- SCREEN --------------------
int screenW = 240;
int screenH = 320;
int cellW = screenW / 3;
int cellH = screenH / 3;

// -------------------- TOUCH CALIBRATION (ADJUST THESE) --------------------
#define TS_MINX 200
#define TS_MAXX 3800
#define TS_MINY 200
#define TS_MAXY 3800

// -------------------- SETUP --------------------
void setup() {
  Serial.begin(115200);
  SerialBT.begin("ESP32_TicTacToe");

  tft.begin();
  tft.setRotation(1); // adjust if needed
  tft.fillScreen(ILI9341_BLACK);

  ts.begin();
  ts.setRotation(1);

  initBoard();
  drawGrid();
}

// -------------------- LOOP --------------------
void loop() {
  handleBluetooth();
  handleTouch();
}

// -------------------- GAME LOGIC --------------------
void initBoard() {
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++)
      board[i][j] = ' ';
}

bool makeMove(int move) {
  int x = move / 3;
  int y = move % 3;

  if (board[x][y] != ' ') return false;

  board[x][y] = currentPlayer;

  if (currentPlayer == 'X')
    drawX(x, y);
  else
    drawO(x, y);

  currentPlayer = (currentPlayer == 'X') ? 'O' : 'X';

  sendBoardState();
  return true;
}

// -------------------- BLUETOOTH --------------------
void handleBluetooth() {
  if (SerialBT.available()) {
    String msg = SerialBT.readStringUntil('\n');
    msg.trim();

    if (msg.startsWith("MOVE:")) {
      int move = msg.substring(5).toInt();
      makeMove(move);
    }
  }
}

void sendBoardState() {
  String msg = "BOARD:";

  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      msg += board[i][j];
      if (!(i == 2 && j == 2)) msg += ",";
    }
  }

  SerialBT.println(msg);
}

// -------------------- TOUCH --------------------
void handleTouch() {
  if (ts.touched()) {
    TS_Point p = ts.getPoint();

    int x = map(p.x, TS_MINX, TS_MAXX, 0, screenW);
    int y = map(p.y, TS_MINY, TS_MAXY, 0, screenH);

    int gridX = x / cellW;
    int gridY = y / cellH;

    int move = gridX * 3 + gridY;

    makeMove(move);

    delay(300); // debounce
  }
}

// -------------------- DRAWING --------------------
void drawGrid() {
  tft.fillScreen(ILI9341_BLACK);

  for (int i = 1; i < 3; i++) {
    tft.drawLine(i * cellW, 0, i * cellW, screenH, ILI9341_WHITE);
    tft.drawLine(0, i * cellH, screenW, i * cellH, ILI9341_WHITE);
  }
}

void drawX(int x, int y) {
  int startX = x * cellW;
  int startY = y * cellH;

  tft.drawLine(startX + 10, startY + 10, startX + cellW - 10, startY + cellH - 10, ILI9341_RED);
  tft.drawLine(startX + cellW - 10, startY + 10, startX + 10, startY + cellH - 10, ILI9341_RED);
}

void drawO(int x, int y) {
  int centerX = x * cellW + cellW / 2;
  int centerY = y * cellH + cellH / 2;

  int radius = min(cellW, cellH) / 3;
  tft.drawCircle(centerX, centerY, radius, ILI9341_BLUE);
}