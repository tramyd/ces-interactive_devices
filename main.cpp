#include <Arduino.h>

// ─────────────────────────────────────────────
//  CONSTELLATION NAVIGATOR — ESP32 FIRMWARE
//
//  Wiring:
//    PAD_NEXT  → T0 / GPIO4  → copper tape (next constellation)
//    PAD_PREV  → T3 / GPIO15 → copper tape (previous constellation)
//
//  Serial output (JSON, one line per event):
//    {"event":"NEXT","t":12345}
//    {"event":"PREV","t":12345}
//    {"event":"READY","t":0}
// ─────────────────────────────────────────────

// Set to 1 to print raw touch values every 200ms for calibration.
// Set back to 0 once your threshold is dialled in.
#define DEBUG_RAW 1

#define PAD_NEXT        T2   // GPIO2  — next constellation
#define PAD_PREV        T3    // GPIO15 — previous constellation

#define TOUCH_THRESHOLD 55   // below = touched; raise if false triggers
#define DEBOUNCE_MS     350   // ms to ignore re-triggers after a touch
#define BAUD_RATE       115200

struct TouchPad {
  uint8_t     pin;
  const char* event;
  const char* label;
  uint32_t    lastTouch;
  bool        active;
};

TouchPad pads[] = {
  { PAD_NEXT, "NEXT", "t2_next", 0, false },
  { PAD_PREV, "PREV", "t3_prev", 0, false },
};

const uint8_t PAD_COUNT = sizeof(pads) / sizeof(pads[0]);

void sendEvent(const TouchPad& pad) {
  Serial.print("{\"event\":\"");
  Serial.print(pad.event);
  Serial.print("\",\"t\":");
  Serial.print(millis());
  Serial.println("}");
}

void setup() {
  Serial.begin(BAUD_RATE);
  delay(500);
  Serial.println("{\"event\":\"READY\",\"t\":0}");
  Serial.println("# PAD_NEXT → T2/GPIO2");
  Serial.println("# PAD_PREV → T3/GPIO15");
#if DEBUG_RAW
  Serial.println("# DEBUG_RAW on — watch values drop when you touch each pad");
  Serial.println("# untouched ~40-80, touched ~5-20. Set threshold between them.");
#endif
}

void loop() {
  uint32_t now = millis();

  for (uint8_t i = 0; i < PAD_COUNT; i++) {
    TouchPad& pad = pads[i];
    uint16_t  raw = touchRead(pad.pin);
    bool   touched = raw < TOUCH_THRESHOLD;

    if (touched && !pad.active) {
      if (now - pad.lastTouch > DEBOUNCE_MS) {
        pad.active    = true;
        pad.lastTouch = now;
        sendEvent(pad);
      }
    } else if (!touched && pad.active) {
      pad.active = false;
    }
  }

#if DEBUG_RAW
  static uint32_t lastPrint = 0;
  if (now - lastPrint >= 200) {
    lastPrint = now;
    Serial.print("{\"raw\":{");
    for (uint8_t i = 0; i < PAD_COUNT; i++) {
      Serial.print("\"");
      Serial.print(pads[i].label);
      Serial.print("\":");
      Serial.print(touchRead(pads[i].pin));
      if (i < PAD_COUNT - 1) Serial.print(",");
    }
    Serial.print("},\"threshold\":");
    Serial.print(TOUCH_THRESHOLD);
    Serial.println("}");
  }
#endif

  delay(1);
}