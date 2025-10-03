#include <Arduino.h>
#include "AudioTools.h"           // from arduino-audio-tools
#include "BluetoothA2DPSink.h"

AnalogAudioStream out;          // AudioTools output -> internal DAC (GPIO25,26)
BluetoothA2DPSink a2dp_sink(out);

void setup() {
  Serial.begin(115200);
  delay(50);
  Serial.println("A2DP -> internal DAC (GPIO25)");
  a2dp_sink.start("ESP32-DAC-Speaker");
}

void loop() {
  // nothing here
}
