#include <LiquidCrystal.h>
#include <EEPROM.h>

// LCD pins: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

// Joystick pins
const int joyX = A0;
const int joyY = A1;
const int joyButton = 7;

// Buzzer pin
const int buzzer = 8;

// -------------------------
// PLAYER + WEAPONS
// -------------------------
int playerX = 0;
int playerY = 1;

// Weapon selection
// 0 = Double Shot
// 1 = Charge Shot
int selectedWeapon = 0;

// DOUBLE-SHOT LASERS
int laserX[2] = { -1, -1 };
int laserY[2] = { -1, -1 };
bool laserActive = false;

// CHARGE SHOT
bool charging = false;
unsigned long chargeStart = 0;
int chargeLevel = 0; // 1=small, 2=medium, 3=full

// -------------------------
// ENEMIES + BOSSES
// -------------------------
int enemyX = 15;
int enemyY = 0;

// Normal boss
bool bossActive = false;
int bossX = 15;
int bossY = 0;
int bossHP = 10;
unsigned long lastBossMove = 0;

// Mega boss (3 tiles wide)
bool megaBossActive = false;
int megaBossX = 15;
int megaBossY = 0;
int megaBossHP = 30;
unsigned long lastMegaBossMove = 0;

// Mega boss beam attack
bool megaBeamActive = false;
unsigned long megaBeamStart = 0;
unsigned long lastMegaBeamTime = 0;
const unsigned long megaBeamInterval = 2000;
const unsigned long megaBeamDuration = 300;

// -------------------------
// SCORE + HEALTH
// -------------------------
int score = 0;
int health = 3;
int highScore = 0;

// Cooldown
unsigned long lastShotTime = 0;

// -------------------------
// BACKGROUND MUSIC
// -------------------------
unsigned long lastNoteTime = 0;
int musicIndex = 0;

int melody[] = { 440, 494, 523, 587, 659, 587, 523, 494 };
int noteCount = 8;

// -------------------------
// POWER-UPS
// -------------------------
bool powerupActive = false;
int powerupType = 0; // 1=Rapid Fire, 2=Shield, 3=Double Score
int powerupX = 16;
int powerupY = 0;
unsigned long powerupEndTime = 0;
unsigned long lastPowerupSpawn = 0;

// -------------------------
// SOUND EFFECTS
// -------------------------
void soundLaser() { tone(buzzer, 900, 60); }
void soundChargeSmall() { tone(buzzer, 500, 80); }
void soundChargeMedium() { tone(buzzer, 400, 120); }
void soundChargeFull() { tone(buzzer, 300, 200); }
void soundHit() { tone(buzzer, 200, 120); }
void soundDamage() { tone(buzzer, 120, 200); }
void soundBossHit() { tone(buzzer, 600, 80); }
void soundBossDeath() { tone(buzzer, 150, 300); }
void soundGameOver() {
  tone(buzzer, 300, 300);
  delay(300);
  tone(buzzer, 150, 500);
}

// -------------------------
// MUSIC
// -------------------------
void playBackgroundMusic() {
  unsigned long now = millis();
  if (now - lastNoteTime > 180) {
    lastNoteTime = now;
    tone(buzzer, melody[musicIndex], 150);
    musicIndex++;
    if (musicIndex >= noteCount) musicIndex = 0;
  }
}

// -------------------------
// TITLE SCREEN
// -------------------------
void titleScreen() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(" SPACE SHOOTER ");
  lcd.setCursor(0, 1);
  lcd.print("High Score:");
  lcd.print(highScore);

  while (digitalRead(joyButton) == HIGH) {
    playBackgroundMusic();
  }
  delay(300);
}

// -------------------------
// WEAPON SELECT MENU
// -------------------------
void weaponSelectMenu() {
  int cursor = 0; // 0 = Double Shot, 1 = Charge Shot

  while (true) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Select Weapon:");

    lcd.setCursor(0, 1);
    if (cursor == 0) lcd.print(">Double");
    else lcd.print(" Double");

    lcd.setCursor(9, 1);
    if (cursor == 1) lcd.print(">Charge");
    else lcd.print(" Charge");

    // Read joystick
    int yVal = analogRead(joyY);

    if (yVal < 400) cursor = 0;
    if (yVal > 600) cursor = 1;

    // Confirm selection
    if (digitalRead(joyButton) == LOW) {
      selectedWeapon = cursor;
      delay(300);
      return;
    }

    playBackgroundMusic();
    delay(120);
  }
}

// -------------------------
// RESET GAME
// -------------------------
void resetGame() {
  score = 0;
  health = 3;
  playerX = 0;
  playerY = 1;

  laserActive = false;
  charging = false;

  bossActive = false;
  megaBossActive = false;
  megaBeamActive = false;

  powerupActive = false;

  enemyX = 15;
  enemyY = random(0, 2);
}

// -------------------------
// SPRITES
// -------------------------
byte shipChar[8] = {
  B00100, B01110, B11111, B11111,
  B01110, B00100, B00000, B00000
};

byte alienChar[8] = {
  B11111, B10101, B11111, B01110,
  B01110, B00100, B00000, B00000
};

byte laserChar[8] = {
  B00100, B00100, B00100, B00100,
  B00100, B00000, B00000, B00000
};

byte bossChar[8] = {
  B11111, B10101, B11111, B10101,
  B11111, B01110, B00100, B00000
};

// -------------------------
// SETUP
// -------------------------
void setup() {
  lcd.begin(16, 2);
  pinMode(joyButton, INPUT_PULLUP);
  pinMode(buzzer, OUTPUT);

  lcd.createChar(0, shipChar);
  lcd.createChar(1, alienChar);
  lcd.createChar(2, laserChar);
  lcd.createChar(3, bossChar);

  highScore = EEPROM.read(0);

  titleScreen();
  weaponSelectMenu();   // <-- NEW UI HERE
  resetGame();
}
// -------------------------
// POWER-UP SPAWN
// -------------------------
void spawnPowerup() {
  if (powerupActive) return;
  if (millis() - lastPowerupSpawn < random(8000, 14000)) return;

  lastPowerupSpawn = millis();
  powerupActive = true;
  powerupType = random(1, 4);
  powerupX = 15;
  powerupY = random(0, 2);
}

// -------------------------
// MAIN GAME LOGIC
// -------------------------
void gameLogic() {

  // -------------------------
  // PLAYER MOVEMENT
  // -------------------------
  int xVal = analogRead(joyX);
  int yVal = analogRead(joyY);

  if (xVal < 400) playerX--;
  if (xVal > 600) playerX++;
  if (yVal < 400) playerY = 0;
  if (yVal > 600) playerY = 1;

  if (playerX < 0) playerX = 0;
  if (playerX > 15) playerX = 15;

  // -------------------------
  // POWER-UP MOVEMENT
  // -------------------------
  spawnPowerup();

  if (powerupActive) {
    powerupX--;
    if (powerupX < 0) powerupActive = false;
  }

  // Collect power-up
  if (powerupActive && playerX == powerupX && playerY == powerupY) {
    powerupActive = false;

    if (powerupType == 1) powerupEndTime = millis() + 8000;      // Rapid Fire
    if (powerupType == 2) powerupEndTime = millis() + 999999;    // Shield
    if (powerupType == 3) powerupEndTime = millis() + 10000;     // Double Score
  }

  // -------------------------
  // MEGA BOSS SPAWN (EVERY 70 POINTS)
  // -------------------------
  if (!megaBossActive && score > 0 && score % 70 == 0) {
    megaBossActive = true;
    megaBossHP = 4;
    megaBossX = 15;
    megaBossY = 0;
    bossActive = false; // override normal boss
  }

  // -------------------------
  // SHOOTING INPUT
  // -------------------------
  bool buttonPressed = (digitalRead(joyButton) == LOW);
  unsigned long now = millis();

  // -------------------------
  // CHARGE SHOT (if selected)
  // -------------------------
  if (selectedWeapon == 1) {

    // Start charging
    if (buttonPressed && !charging && !laserActive) {
      charging = true;
      chargeStart = millis();
      chargeLevel = 0;
    }

    // Build charge
    if (charging && buttonPressed) {
      unsigned long held = millis() - chargeStart;

      if (held > 2000) chargeLevel = 3;
      else if (held > 1000) chargeLevel = 2;
      else if (held > 300) chargeLevel = 1;
    }

    // Release → FIRE CHARGE SHOT
    if (charging && !buttonPressed) {
      charging = false;

      if (chargeLevel > 0) {
        if (chargeLevel == 1) soundChargeSmall();
        if (chargeLevel == 2) soundChargeMedium();
        if (chargeLevel == 3) soundChargeFull();

        int dmg = (chargeLevel == 1 ? 2 : chargeLevel == 2 ? 4 : 10);

        // Hit mega boss
        if (megaBossActive && playerY == megaBossY) {
          megaBossHP -= dmg;
          soundBossHit();

          if (megaBossHP <= 0) {
            megaBossActive = false;
            megaBeamActive = false;
            health = 3; // Full heal reward
            score += (powerupType == 3 && millis() < powerupEndTime) ? 20 : 10;
            soundBossDeath();
            enemyX = 15;
            enemyY = random(0, 2);
          }
        }

        // Hit normal boss
        else if (bossActive && playerY == bossY) {
          bossHP -= dmg;
          soundBossHit();

          if (bossHP <= 0) {
            bossActive = false;
            score += (powerupType == 3 && millis() < powerupEndTime) ? 10 : 5;
            soundBossDeath();
            enemyX = 15;
            enemyY = random(0, 2);
          }
        }

        // Hit normal enemy
        else if (!bossActive && !megaBossActive && playerY == enemyY) {
          score += (powerupType == 3 && millis() < powerupEndTime) ? 2 : 1;
          soundHit();
          enemyX = 15;
          enemyY = random(0, 2);
        }

        lastShotTime = millis();
        chargeLevel = 0;
      }
    }
  }

  // -------------------------
  // DOUBLE SHOT (if selected)
  // -------------------------
  // DOUBLE SHOT (if selected)
if (selectedWeapon == 0) {
  int cooldown = (powerupType == 1 && millis() < powerupEndTime) ? 300 : 1000;

  if (buttonPressed && !laserActive && (now - lastShotTime >= cooldown)) {
    laserActive = true;

    // Vertical double shot: one laser on each row
    laserX[0] = playerX + 1;
    laserY[0] = playerY;  // same row as player

    laserX[1] = playerX + 1;
    laserY[1] = (playerY == 0) ? 1 : 0;  // opposite row

    lastShotTime = now;
    soundLaser();
  }
}

  // -------------------------
  // LASER MOVEMENT
  // -------------------------
  if (laserActive) {
    for (int i = 0; i < 2; i++) {
      laserX[i] += 2;

      // Hit mega boss (3 tiles wide)
      if (megaBossActive &&
          laserY[i] == megaBossY &&
          laserX[i] >= megaBossX &&
          laserX[i] <= megaBossX + 2) {

        megaBossHP--;
        laserX[i] = -1;
        soundBossHit();

        if (megaBossHP <= 0) {
          megaBossActive = false;
          megaBeamActive = false;
          health = 3; // Full heal
          score += (powerupType == 3 && millis() < powerupEndTime) ? 20 : 10;
          soundBossDeath();
          enemyX = 15;
          enemyY = random(0, 2);
        }
      }

      // Hit normal boss
      else if (bossActive &&
               laserY[i] == bossY &&
               laserX[i] >= bossX) {

        bossHP--;
        laserX[i] = -1;
        soundBossHit();

        if (bossHP <= 0) {
          bossActive = false;
          score += (powerupType == 3 && millis() < powerupEndTime) ? 10 : 5;
          soundBossDeath();
          enemyX = 15;
          enemyY = random(0, 2);
        }
      }

      // Hit normal enemy
      else if (!bossActive && !megaBossActive &&
               laserY[i] == enemyY &&
               laserX[i] >= enemyX) {

        score += (powerupType == 3 && millis() < powerupEndTime) ? 2 : 1;
        laserX[i] = -1;
        soundHit();
        enemyX = 15;
        enemyY = random(0, 2);
      }

      if (laserX[i] > 15) laserX[i] = -1;
    }

    if (laserX[0] == -1 && laserX[1] == -1) {
      laserActive = false;
    }
  }

  // -------------------------
  // NORMAL BOSS SPAWN (EVERY 10 POINTS)
  // -------------------------
  if (!megaBossActive && !bossActive && score > 0 && score % 10 == 0) {
    bossActive = true;
    bossHP = 2;
    bossX = 15;
    bossY = 0;
  }

  // -------------------------
  // MEGA BOSS MOVEMENT + BEAM ATTACK
  // -------------------------
  if (megaBossActive) {

    // Movement
    if (millis() - lastMegaBossMove > 300) {
      lastMegaBossMove = millis();
      megaBossX--;
    }

    // Beam attack
    if (!megaBeamActive && millis() - lastMegaBeamTime > megaBeamInterval) {
      megaBeamActive = true;
      megaBeamStart = millis();
      lastMegaBeamTime = millis();

      // Damage player
      if (playerY == megaBossY) {
        if (powerupType == 2 && millis() < powerupEndTime) {
          powerupEndTime = 0;
        } else {
          health -= 2;
          soundDamage();
        }
      }
    }

    // Turn off beam
    if (megaBeamActive && millis() - megaBeamStart > megaBeamDuration) {
      megaBeamActive = false;
    }

    // Mega boss passes player
    if (megaBossX < -2) {
      if (powerupType == 2 && millis() < powerupEndTime) {
        powerupEndTime = 0;
      } else {
        health -= 2;
        soundDamage();
      }
      megaBossActive = false;
      megaBeamActive = false;
      enemyX = 15;
      enemyY = random(0, 2);
    }
  }

  // -------------------------
  // NORMAL BOSS MOVEMENT
  // -------------------------
  if (bossActive) {
    if (millis() - lastBossMove > 250) {
      lastBossMove = millis();
      bossX--;
    }

    if (bossX < 0) {
      if (powerupType == 2 && millis() < powerupEndTime) {
        powerupEndTime = 0;
      } else {
        health -= 2;
        soundDamage();
      }
      bossActive = false;
      enemyX = 15;
      enemyY = random(0, 2);
    }
  }

  // -------------------------
  // NORMAL ENEMY MOVEMENT
  // -------------------------
  if (!bossActive && !megaBossActive) {
    enemyX--;
    if (enemyX < 0) {
      if (powerupType == 2 && millis() < powerupEndTime) {
        powerupEndTime = 0;
      } else {
        health--;
        soundDamage();
      }
      enemyX = 15;
      enemyY = random(0, 2);
    }
  }

  // -------------------------
  // GAME OVER CHECK
  // -------------------------
  if (health <= 0) {

    if (score > highScore) {
      highScore = score;
      EEPROM.write(0, highScore);
    }

    soundGameOver();
    lcd.clear();
    lcd.setCursor(2, 0);
    lcd.print("GAME OVER");
    lcd.setCursor(0, 1);
    lcd.print("Score:");
    lcd.print(score);
    delay(2000);

    // After death → weapon select menu again
    weaponSelectMenu();
    resetGame();
  }
}// -------------------------
// DRAW FRAME
// -------------------------
void drawFrame() {
  lcd.clear();

  // HUD
  lcd.setCursor(0, 0);
  lcd.print("S:");
  lcd.print(score);
  lcd.print(" H:");
  lcd.print(health);

  // Power-up indicator
  if (millis() < powerupEndTime) {
    lcd.setCursor(12, 0);
    if (powerupType == 1) lcd.print("RF");
    if (powerupType == 2) lcd.print("SH");
    if (powerupType == 3) lcd.print("DS");
  }

  // Player
  lcd.setCursor(playerX, playerY);
  lcd.write(byte(0));

  // Enemy / Boss / Mega Boss
  if (megaBossActive) {
    // 3-tile wide mega boss
    for (int i = 0; i < 3; i++) {
      int drawX = megaBossX + i;
      if (drawX >= 0 && drawX < 16) {
        lcd.setCursor(drawX, megaBossY);
        lcd.write(byte(3));
      }
    }

    // Mega boss beam visual
    if (megaBeamActive) {
      for (int x = 0; x < 16; x++) {
        lcd.setCursor(x, megaBossY);
        lcd.print("=");
      }
    }

  } else if (bossActive) {
    lcd.setCursor(bossX, bossY);
    lcd.write(byte(3));
  } else {
    lcd.setCursor(enemyX, enemyY);
    lcd.write(byte(1));
  }

  // Power-up on screen
  if (powerupActive) {
    lcd.setCursor(powerupX, powerupY);
    if (powerupType == 1) lcd.print("R");
    if (powerupType == 2) lcd.print("S");
    if (powerupType == 3) lcd.print("D");
  }

  // Double-shot lasers
  for (int i = 0; i < 2; i++) {
    if (laserX[i] != -1) {
      if (laserX[i] >= 0 && laserX[i] < 16) {
        lcd.setCursor(laserX[i], laserY[i]);
        lcd.write(byte(2));
      }
    }
  }
}

// -------------------------
// MAIN LOOP
// -------------------------
void loop() {
  playBackgroundMusic();
  gameLogic();
  drawFrame();
  delay(145);
}