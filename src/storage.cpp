#include "storage.h"
#include <SD.h>
#include <SPI.h>
#include "config.h"

static bool ready = false;
static bool directoryReady = false;

const char* storageErrorText() {
  if (!ready) return "SD mount failed";
  return directoryReady ? "SD ready" : "Game directory failed";
}

bool storageBegin() {
  if (!ready) SD.end();
  ready = SD.begin(PIN_SD_CS, SPI, 25000000);
  directoryReady = ready && (SD.exists("/hollowroad") || SD.mkdir("/hollowroad"));
  return ready && directoryReady;
}

bool storageReady() { return ready && directoryReady; }
