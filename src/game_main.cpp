#include <M5Cardputer.h>
#include <SPI.h>
#include <cctype>
#include <cstring>

#include "config.h"
#include "hollowroad.h"
#include "storage.h"

namespace {
bool gameActive = false;
char heldKeys[16] = "";

void reportError(const char* message) {
  M5Cardputer.Display.fillScreen(TFT_BLACK);
  M5Cardputer.Display.setTextColor(TFT_RED, TFT_BLACK);
  M5Cardputer.Display.setTextSize(1);
  M5Cardputer.Display.setCursor(8, 58);
  M5Cardputer.Display.println(message);
  Serial.printf("[game] %s\n", message);
}

void handleGameKeys() {
  auto& keyboard = M5Cardputer.Keyboard;
  const auto& keys = keyboard.keysState();
  // Only newly pressed characters become commands; held movement keys repeat via isKeyPressed.
  char held[16] = "";
  size_t count = 0;
  for (char key : keys.word) {
    char c = static_cast<char>(tolower(static_cast<unsigned char>(key)));
    if (count + 1 < sizeof(held)) held[count++] = c;
    if (!strchr(heldKeys, c)) hollowRoadKey(c);
  }
  held[count] = 0;
  memcpy(heldKeys, held, sizeof(heldKeys));
  hollowRoadSetKeys(keyboard.isKeyPressed(';') || keyboard.isKeyPressed('w'),
                    keyboard.isKeyPressed('.') || keyboard.isKeyPressed('s'),
                    keyboard.isKeyPressed(',') || keyboard.isKeyPressed('a'),
                    keyboard.isKeyPressed('/') || keyboard.isKeyPressed('d'),
                    keys.enter, keys.del, keys.space);
}
}  // namespace

void setup() {
  auto config = M5.config();
  M5Cardputer.begin(config, true);
  Serial.setTxBufferSize(4096);
  Serial.begin(115200);
  // Logs must never stall gameplay when no host is reading USB serial.
  Serial.setTxTimeoutMs(0);
  M5Cardputer.Display.setRotation(0);
  M5Cardputer.Display.setBrightness(120);

  SPI.begin(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI);
  if (!storageBegin()) {
    reportError("SD game cache unavailable");
    return;
  }

  hollowRoadSetup();
  if (!hollowRoadReady() || !hollowRoadAttachFrame()) {
    reportError("Game could not start");
    return;
  }

  M5Cardputer.Display.fillScreen(TFT_BLACK);
  hollowRoadSetActive(true);
  gameActive = true;
}

void loop() {
  M5Cardputer.update();
  if (!gameActive) {
    delay(50);
    return;
  }
  handleGameKeys();
  hollowRoadLoop();
}
