// =============================================================
// "My 2026 -> 2027 Story Game"
//
// 5 levels = 5 achievements. Grab the item, then reach the door.
// Every level has a trick. Fall or get hit = the level restarts.
// LEFT/RIGHT = walk   UP or CLICK = jump   DOWN = fast fall
// =============================================================
#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 10, 5, 4, 3, 2);   // RS, E, D4, D5, D6, D7

const int JOY_X = A0, JOY_Y = A1, JOY_SW = 7;
const int RGB_RED_PIN = 9, RGB_GREEN_PIN = 6, RGB_BLUE_PIN = 13;
const int BUZZER_PIN_A = 12, BUZZER_PIN_B = 11;
const bool COMMON_ANODE = false;

const int JOY_LOW = 300, JOY_HIGH = 720;
const unsigned long TICK_MS = 30, STEP_MS = 150, ROCK_MS = 240;
const float GRAVITY = 0.16, JUMP_SPEED = 1.65;
const int TOTAL_GOALS = 5;

const char* storyLine1[TOTAL_GOALS] = {
  "FOOTBALL WIN!", "ACADEMICS!", "ORACLE JAVA!", "14 ARDUINO PROJ", "INSTAGRAM!" };
const char* storyLine2[TOTAL_GOALS] = {
  "2026 Pitch Star!", "Hard Work Paid!", "Exam Cleared!", "Built in 1 Year!", "Creator Journey!" };

const bool goalColor[TOTAL_GOALS][3] = {
  {0,1,0}, {1,1,0}, {0,1,1}, {1,0,1}, {0,0,1} };
const bool partyColors[7][3] = {
  {1,0,0}, {1,1,0}, {0,1,0}, {0,1,1}, {0,0,1}, {1,0,1}, {1,1,1} };


// ---------- Sprites ----------
// Player frames (facing right): idle, step A, step B, jump, blink/wave
const byte playerFrames[5][8] = {
  {B01110,B01110,B00100,B01110,B10101,B00100,B01010,B01010},
  {B01110,B01110,B00100,B01111,B10100,B00100,B01011,B10000},
  {B01110,B01110,B00100,B00110,B00101,B00100,B00110,B00100},
  {B01110,B01110,B10101,B01110,B00100,B01110,B10001,B00000},
  {B01110,B01111,B00101,B01110,B10100,B00100,B01010,B01010}
};
byte icons[TOTAL_GOALS][8] = {
  {B01110,B10101,B11011,B10101,B11011,B10101,B01110,B00000},  // ball
  {B00000,B11011,B10101,B10101,B10101,B11011,B00000,B00000},  // book
  {B01010,B10100,B00000,B11110,B11111,B11110,B01100,B11110},  // coffee
  {B01010,B11111,B10101,B11111,B10101,B11111,B01010,B00000},  // chip
  {B00110,B11111,B10001,B10101,B10001,B11111,B00000,B00000}   // camera
};
byte fireMed[8]    = {B00100,B10101,B01110,B11011,B01110,B10101,B00100,B00000};
byte fireBig[8]    = {B10101,B01010,B10001,B00100,B10001,B01010,B10101,B00000};
byte heart[8]      = {B00000,B01010,B11111,B11111,B01110,B00100,B00000,B00000};
byte doorShut[8] = {B11111,B10001,B10001,B10011,B10001,B10001,B10001,B11111};
byte doorHalf[8] = {B11111,B11001,B11001,B11001,B11001,B11001,B11001,B11111};
byte doorOpen[8] = {B10001,B10001,B10001,B10001,B10001,B10001,B10001,B11111};
byte doorTop[8]  = {B00000,B00000,B00000,B01110,B11111,B10001,B10001,B11111};
byte spikes[8]   = {B00000,B00000,B00100,B00100,B01110,B01110,B11111,B11111};
byte rockSpr[8]  = {B00000,B00000,B01110,B11111,B11011,B11111,B01110,B00000};

// ---------- Levels ----------
const char* levelName[5] = { "Watch your step", "Pop quiz!", "Shy door",
                             "Incoming!", "Filter: Mirror" };
const int  itemCol[5]  = { 11, 5, 12, 8, 7 };
const bool itemHigh[5] = { false, true, true, true, false };

// CGRAM: 0,1 player | 2 item | 3 door | 4 door top | 6 spikes | 7 rock

// ---------- State ----------
enum GameState { TITLE_SCREEN, PLAYING, FINALE_2027 };
GameState state = TITLE_SCREEN;
int level = 0, playerCol = 0, facing = 1;
float height = 0, velocity = 0;
bool airborne = false, jumpWasHeld = false, hasItem = false, playerHidden = false;
int walkPhase = 0, jumpBuffer = 0, sink = 0;
unsigned long lastStep = 0, lastTick = 0, lastInput = 0, lastRock = 0, tickCount = 0;

// trap state
int holeA = -1, holeB = -1, spikeCol = -1, rockCol = -1, doorCol = 15;
bool trapFired = false, doorIsOpen = false;

char shown[2][16];
byte topCache[8], botCache[8];
bool topUsed = false;

// ---------- Hardware helpers ----------
void setRGB(bool r, bool g, bool b) {
  digitalWrite(RGB_RED_PIN,   r != COMMON_ANODE);
  digitalWrite(RGB_GREEN_PIN, g != COMMON_ANODE);
  digitalWrite(RGB_BLUE_PIN,  b != COMMON_ANODE);
}
void setColor(const bool c[3]) { setRGB(c[0], c[1], c[2]); }
void party(int i) { setColor(partyColors[i % 7]); }

void beep(int freq, int ms) {         // push-pull square wave
  if (freq <= 0) { delay(ms); return; }
  long half = 500000L / freq;
  long cycles = (long)freq * ms / 1000L;
  for (long i = 0; i < cycles; i++) {
    digitalWrite(BUZZER_PIN_A, HIGH); digitalWrite(BUZZER_PIN_B, LOW);
    delayMicroseconds(half);
    digitalWrite(BUZZER_PIN_A, LOW);  digitalWrite(BUZZER_PIN_B, HIGH);
    delayMicroseconds(half);
  }
  digitalWrite(BUZZER_PIN_B, LOW);
}

bool joystickClicked() {
  static int lastRead = HIGH, stable = HIGH;
  static unsigned long changed = 0;
  int r = digitalRead(JOY_SW);
  if (r != lastRead) changed = millis();
  lastRead = r;
  if (millis() - changed > 35 && r != stable) {
    stable = r;
    return stable == LOW;
  }
  return false;
}

void waitRelease() {
  while (digitalRead(JOY_SW) == LOW) delay(10);
  delay(40);
  joystickClicked();
}

void invalidate() {                   // force a full redraw
  memset(shown, 0, sizeof(shown));
  memset(topCache, 0xFF, 8);
  memset(botCache, 0xFF, 8);
}

void printCentered(int row, const char* text) {
  lcd.setCursor((16 - (int)strlen(text)) / 2, row);
  lcd.print(text);
}

void curtainWipe() {
  for (int c = 0; c < 8; c++) {
    for (int r = 0; r < 2; r++) {
      lcd.setCursor(c, r);      lcd.write(byte(255));
      lcd.setCursor(15 - c, r); lcd.write(byte(255));
    }
    delay(28);
  }
  lcd.clear();
  invalidate();
}

void playMilestoneSound(int i) {
  if (i == 0)      { beep(2400, 90); delay(30); beep(2600, 160); }
  else if (i == 1) { beep(1318, 90); beep(1760, 160); }
  else if (i == 2) { beep(1046, 70); beep(1318, 70); beep(1568, 140); }
  else if (i == 3) { beep(880, 60); beep(1174, 60); beep(1568, 60); beep(2093, 150); }
  else             { beep(2200, 35); delay(45); beep(1800, 130); }
}

// ---------- Drawing ----------
byte mirrorRow(byte v) {
  byte out = 0;
  for (int b = 0; b < 5; b++) if (v & (1 << b)) out |= 1 << (4 - b);
  return out;
}

void uploadIfChanged(byte slot, byte* data, byte* cache) {
  if (memcmp(data, cache, 8) != 0) {
    memcpy(cache, data, 8);
    lcd.createChar(slot, data);
  }
}

void buildPlayer() {
  int h = (int)floor(height + 0.5);
  int frame = airborne ? 3 : (millis() - lastInput < 220 ? 1 + walkPhase % 2 : 0);
  byte top[8] = {0}, bot[8] = {0};
  for (int y = 0; y < 8; y++) {
    byte row = playerFrames[frame][y];
    if (facing < 0) row = mirrorRow(row);
    row >>= sink;                                   // stepping into a door
    int sy = 8 + y - h;
    if (sy >= 0 && sy < 8) top[sy] |= row;
    else if (sy >= 8 && sy < 16) bot[sy - 8] |= row;
  }
  if (playerCol == doorCol && !airborne)            // door frame around him
    for (int y = 0; y < 8; y++) bot[y] |= doorOpen[y];
  topUsed = h > 0;
  if (topUsed) uploadIfChanged(0, top, topCache);
  uploadIfChanged(1, bot, botCache);
}

void put(int row, int col, byte ch) {
  if (col < 0 || col > 15 || (byte)shown[row][col] == ch) return;
  lcd.setCursor(col, row);
  lcd.write(ch);
  shown[row][col] = ch;
}

void render() {
  buildPlayer();
  char scr[2][16];
  for (int c = 0; c < 16; c++) {
    scr[0][c] = ((c * 7 + level * 3) % 11 == 0) ? ((tickCount / 15 + c) % 3 ? '.' : '*') : ' ';
    scr[1][c] = (c == holeA || c == holeB) ? ' ' : '_';
  }
  if (!hasItem) scr[itemHigh[level] ? 0 : 1][itemCol[level]] = 2;
  if (spikeCol >= 0) scr[1][spikeCol] = 6;
  if (rockCol >= 0 && rockCol < 16) scr[1][rockCol] = 7;
  scr[0][doorCol] = 4;
  scr[1][doorCol] = 3;
  if (!playerHidden) {
    if (topUsed) scr[0][playerCol] = 8;             // 8 = CGRAM slot 0
    scr[1][playerCol] = 1;
  }
  for (int r = 0; r < 2; r++)
    for (int c = 0; c < 16; c++) put(r, c, scr[r][c]);
}

void setDoor(byte* shape) { lcd.createChar(3, shape); }

// ---------- Level flow ----------
void resetLevel() {
  playerCol = 0; facing = 1; sink = 0;
  height = velocity = 0; airborne = false; playerHidden = false;
  jumpBuffer = 0; jumpWasHeld = true; hasItem = false;
  holeA = holeB = spikeCol = rockCol = -1;
  trapFired = doorIsOpen = false;
  doorCol = (level == 2) ? 9 : 15;
  lcd.clear();
  invalidate();
  lcd.createChar(2, icons[level]);
  setDoor(doorShut);
  lcd.createChar(4, doorTop);
  lcd.createChar(6, spikes);
  lcd.createChar(7, rockSpr);
  setRGB(true, true, false);                        // yellow level glow
  lastTick = lastInput = millis();
}

void startLevel() {
  curtainWipe();
  lcd.setCursor(4, 0);
  lcd.print("LEVEL ");
  lcd.print(level + 1);
  printCentered(1, levelName[level]);
  beep(784, 90); beep(1046, 120);
  delay(1100);
  resetLevel();
}

void die() {
  setRGB(true, false, false);
  for (int h = 0; h >= -8; h--) {                   // fall / get knocked down
    height = h; airborne = true;
    render();
    beep(900 + h * 80, 30);
  }
  beep(150, 200);
  lcd.clear();
  printCentered(0, "OOPS!");
  printCentered(1, "Try again...");
  delay(900);
  resetLevel();
}

// The door opens, he steps in, the door shuts
void enterDoor() {
  facing = 1;
  setDoor(doorHalf); beep(500, 60); delay(120);
  setDoor(doorOpen); beep(700, 90); delay(200);
  for (sink = 0; sink <= 5; sink++) {
    walkPhase++; lastInput = millis();
    render();
    beep(240, 12); delay(140);
  }
  playerHidden = true;
  render();
  setDoor(doorHalf); delay(120);
  setDoor(doorShut); beep(130, 90); delay(350);
  sink = 0;
}

void achievementCard() {
  setColor(goalColor[level]);
  playMilestoneSound(level);
  curtainWipe();
  const char* lines[2] = { storyLine1[level], storyLine2[level] };
  for (int r = 0; r < 2; r++)
    for (int c = 0; lines[r][c]; c++) {
      lcd.setCursor(c, r);
      lcd.write(lines[r][c]);
      delay(45);
    }
  waitRelease();
  unsigned long start = millis();
  while (millis() - start < 2200 && !joystickClicked()) delay(20);
  waitRelease();
}

// ---------- Big "2027" reveal ----------
byte barTop[8]  = {B11111,B11111,B11111,B00000,B00000,B00000,B00000,B00000};
byte barBot[8]  = {B00000,B00000,B00000,B00000,B00000,B11111,B11111,B11111};
byte barBoth[8] = {B11111,B11111,B11111,B00000,B00000,B11111,B11111,B11111};
// F = full, T = top bar, B = bottom bar, M = both bars
const char big2027[2][16] = { "MMF FTF MMF TTF", "FBB FBF FBB   F" };

byte bigChar(char k) {
  if (k == 'F') return 255;
  if (k == 'T') return 2;
  if (k == 'B') return 3;
  if (k == 'M') return 4;
  return ' ';
}

void walkThroughTo2027() {
  lcd.createChar(4, doorTop);
  // Other side: a door on the left opens and he walks out
  lcd.clear(); invalidate();
  doorCol = 0; playerCol = 0; playerHidden = true;
  height = velocity = 0; airborne = false; facing = 1;
  holeA = holeB = spikeCol = rockCol = -1;
  put(0, 0, 4); put(1, 0, 3);
  delay(500);
  setDoor(doorHalf); beep(500, 60); delay(150);
  setDoor(doorOpen); beep(700, 90); delay(250);
  playerHidden = false;
  for (sink = 4; sink >= 0; sink--) {
    walkPhase++; lastInput = millis();
    buildPlayer(); put(1, 0, 1);
    beep(240, 12); delay(150);
  }
  lcd.createChar(2, barTop);
  lcd.createChar(3, barBot);
  lcd.createChar(4, barBoth);
  doorCol = -1;

  // He walks on the spot while the world scrolls and 2027 slides in
  for (int shift = 0; shift <= 16; shift++) {
    lcd.clear(); invalidate();
    for (int r = 0; r < 2; r++)
      for (int c = 0; c < 15; c++) {
        int x = 16 - shift + c;
        if (x < 16) put(r, x, bigChar(big2027[r][c]));
      }
    if (shift < 14) {               // he stays until the digits reach him
      walkPhase++; lastInput = millis();
      buildPlayer(); put(1, 1, 1);
    }
    party(shift);
    beep(500 + shift * 60, 30);
    delay(170);
  }
  beep(1568, 150); beep(2093, 300);
  delay(2000);
}

void play2027Finale() {
  walkThroughTo2027();
  lcd.createChar(4, fireMed);
  lcd.createChar(5, fireBig);
  lcd.createChar(6, heart);
  lcd.createChar(7, heart);
  for (int n = 3; n >= 1; n--) {
    party(n);
    lcd.clear();
    printCentered(0, "COUNTDOWN...");
    lcd.setCursor(7, 1);
    lcd.print(n);
    beep(1200 + (4 - n) * 320, 170);
    delay(650);
  }

  const int burst[8] = { 2, 13, 7, 4, 11, 1, 9, 14 };
  for (int w = 0; w < 8; w++) {
    int c = burst[w];
    lcd.clear();
    lcd.setCursor(c, 1); lcd.print('|'); beep(650 + w * 70, 35); delay(45);
    lcd.setCursor(c, 1); lcd.print(' ');
    lcd.setCursor(c, 0); lcd.print('^'); beep(1050 + w * 70, 40); delay(55);
    party(w);
    lcd.setCursor(c, 0); lcd.write(byte(4));
    beep(1400, 45); delay(85);
    party(w + 3);
    lcd.setCursor(c, 0); lcd.write(byte(5));
    if (c > 0)  { lcd.setCursor(c - 1, 0); lcd.print('*'); }
    if (c < 15) { lcd.setCursor(c + 1, 0); lcd.print('*'); }
    lcd.setCursor(c, 1); lcd.print('.');
    lcd.setCursor((c + 5) % 16, 1); lcd.print('+');
    beep(180, 70); delay(150);          // deep boom
  }

  lcd.clear();
  printCentered(0, "HAPPY NEW YEAR");
  printCentered(1, "WELCOME 2027!");

  const int melody[28] = {
    392,523,523,523,659,587,523,587,659,523,523,659,784,880,
    880,784,659,659,523,587,523,587,659,523,440,440,392,523 };
  const int beats[28] = {
    240,360,180,240,240,360,180,240,240,360,180,240,240,520,
    240,360,180,240,240,360,180,240,240,360,180,240,240,600 };

  for (int i = 0; i < 28; i++) {
    party(i);
    lcd.setCursor(0, 0);  lcd.write((i % 2) ? byte(6) : byte(5));
    lcd.setCursor(15, 0); lcd.write((i % 2) ? byte(5) : byte(6));
    beep(melody[i], beats[i]);
    delay(45);
    if (digitalRead(JOY_SW) == LOW) break;
  }
  waitRelease();
  lcd.setCursor(0, 1);
  lcd.print(" Click: Replay  ");
}

// ---------- Main game step ----------
void gameTick(bool clicked) {
  unsigned long now = millis();
  tickCount++;
  int x = analogRead(JOY_X), y = analogRead(JOY_Y);

  bool held = (y < JOY_LOW) || digitalRead(JOY_SW) == LOW;
  if ((held && !jumpWasHeld) || clicked) jumpBuffer = 5;
  if (jumpBuffer > 0 && !airborne) {
    airborne = true; velocity = JUMP_SPEED; jumpBuffer = 0;
    beep(700, 12); beep(1100, 12);
  }
  if (jumpBuffer > 0) jumpBuffer--;
  if (!held && jumpWasHeld && velocity > 0) velocity *= 0.55;
  jumpWasHeld = held;

  if (airborne) {
    velocity -= GRAVITY;
    if (y > JOY_HIGH) velocity -= GRAVITY * 3;
    height = min(height + velocity, 8.0f);
    if (height <= 0) { height = velocity = 0; airborne = false; beep(150, 18); }
  }

  int dir = (x < JOY_LOW) ? -1 : (x > JOY_HIGH ? 1 : 0);
  if (level == 4 && hasItem) dir = -dir;            // mirrored controls!
  if (dir != 0) {
    facing = dir;
    lastInput = now;
    if (now - lastStep >= STEP_MS) {
      lastStep = now;
      int next = constrain(playerCol + dir, 0, 15);
      if (next != playerCol) {
        playerCol = next;
        walkPhase++;
        if (!airborne) beep(walkPhase % 2 ? 220 : 180, 8);
      }
    }
  }

  // ---- Devil tricks ----
  if (!trapFired) {
    if (level == 0 && playerCol >= 6) { holeA = 8; trapFired = true; beep(110, 80); }
    if (level == 1 && hasItem && playerCol >= 7) { spikeCol = 9; trapFired = true; beep(2000, 40); }
    if (level == 2 && hasItem && abs(playerCol - doorCol) <= 2) {
      doorCol = 15; spikeCol = 13; trapFired = true; beep(1500, 60); beep(900, 60);
    }
    if (level == 3 && playerCol >= 3) { rockCol = 15; lastRock = now; trapFired = true; beep(200, 80); }
    if (level == 4 && hasItem) {
      holeA = 11; trapFired = true;
      lcd.clear(); printCentered(0, "MIRROR MODE!"); printCentered(1, "<- is now ->");
      beep(1800, 80); beep(900, 120); delay(1000);
      lcd.clear(); invalidate(); lastTick = millis();
    }
  }
  if (rockCol >= 0 && now - lastRock >= ROCK_MS) { lastRock = now; rockCol--; }

  // ---- Danger ----
  if (height < 3 && (playerCol == holeA || playerCol == holeB ||
                     playerCol == spikeCol || playerCol == rockCol)) { die(); return; }

  // ---- Item ----
  if (!hasItem && playerCol == itemCol[level] && (itemHigh[level] ? height >= 5 : height < 4)) {
    hasItem = true;
    setColor(goalColor[level]);
    playMilestoneSound(level);
  }
  if (hasItem && !doorIsOpen && abs(playerCol - doorCol) <= 2) {
    doorIsOpen = true;
    setDoor(doorHalf); beep(600, 40);
    setDoor(doorOpen);
  }

  render();

  // ---- Door ----
  if (hasItem && playerCol == doorCol && !airborne) {
    enterDoor();
    achievementCard();
    level++;
    if (level >= 5) {
      state = FINALE_2027;
      setDoor(doorShut);
      play2027Finale();
    } else {
      startLevel();
    }
  }
}

// ---------- Screens ----------
void showTitleScreen() {
  lcd.clear();
  invalidate();
  lcd.createChar(1, (uint8_t*)playerFrames[0]);
  lcd.createChar(7, heart);
  printCentered(0, "2026 -> 2027");
  printCentered(1, "Click to Start");
}

void startNewStory() {
  level = 0;
  state = PLAYING;
  startLevel();
}

void setup() {
  pinMode(JOY_SW, INPUT_PULLUP);
  pinMode(RGB_RED_PIN, OUTPUT);
  pinMode(RGB_GREEN_PIN, OUTPUT);
  pinMode(RGB_BLUE_PIN, OUTPUT);
  pinMode(BUZZER_PIN_A, OUTPUT);
  pinMode(BUZZER_PIN_B, OUTPUT);
  lcd.begin(16, 2);
  for (int i = 0; i < 3; i++) { party(i * 2); beep(523 + i * 260, 100); delay(150); }
  showTitleScreen();
}

void loop() {
  bool clicked = joystickClicked();
  unsigned long now = millis();

  if (state == PLAYING) {
    static bool pending = false;      // remember clicks between ticks
    pending = pending || clicked;
    if (now - lastTick >= TICK_MS) {
      lastTick = now;
      gameTick(pending);
      pending = false;
    }
    return;
  }

  // Title and end screens: twinkle + RGB cycle
  static unsigned long lastAnim = 0;
  static int frame = 0;
  if (now - lastAnim >= 300) {
    lastAnim = now;
    frame++;
    party(frame);
    lcd.setCursor(0, 0);  lcd.write((frame % 2) ? byte(7) : byte(' '));
    lcd.setCursor(15, 0); lcd.write((frame % 2) ? byte(' ') : byte(7));
    if (state == TITLE_SCREEN) {      // hero waves on the title screen
      lcd.setCursor(0, 1);
      lcd.write((frame % 2) ? byte(1) : byte(' '));
    }
  }
  if (clicked) {
    waitRelease();
    if (state == TITLE_SCREEN) startNewStory();
    else { state = TITLE_SCREEN; showTitleScreen(); }
  }
}
