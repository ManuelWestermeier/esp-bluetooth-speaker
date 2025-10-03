#include <Arduino.h>
#include "BluetoothA2DPSink.h"

BluetoothA2DPSink a2dp_sink;

// Callback: convert A2DP PCM samples → DAC output
void audio_data_callback(const uint8_t *data, uint32_t len) {
  // Each frame = 16-bit stereo PCM
  for (uint32_t i = 0; i < len; i += 4) {
    int16_t sample = *(int16_t *)(data + i);   // left channel
    uint8_t dac_value = (sample >> 8) + 128;   // convert 16-bit signed → 8-bit unsigned
    dacWrite(25, dac_value);                   // send to DAC (GPIO25)
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("🔊 Starting ESP32 Bluetooth Speaker (DAC on GPIO25)");

  // Assign callback
  a2dp_sink.set_stream_reader(audio_data_callback, false);

  // Start Bluetooth sink
  a2dp_sink.start("ESP32-Speaker");
}

void loop() {
  // Nothing needed, A2DP runs in background
}
