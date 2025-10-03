#include <Arduino.h>
#include "AudioTools.h"
#include "BluetoothA2DPSink.h"

// --- Button ---
#define BUTTON_PIN 0
#define LED_BUILDIN 2

unsigned long pressStart = 0;
unsigned long lastStep = 0;
bool buttonPressed = false;

// --- Volume and Balance ---
float volume = 1.0f;  // 1.0 = 100%
float balance = 0.0f; // -1.0 = left, 0.0 = center, +1.0 = right

// --- Audio output to DAC ---
AnalogAudioStream audio_out;
BluetoothA2DPSink a2dp_sink;

// --- Audio callback ---
void audio_callback(const uint8_t *data, uint32_t length)
{
  int16_t *samples = (int16_t *)data;
  uint32_t count = length / 2;

  for (uint32_t i = 0; i < count; i++)
  {
    float s = samples[i] * volume;

    // Apply balance
    if (i % 2 == 0)
    { // left
      if (balance < 0)
        s *= (1.0f + balance);
    }
    else
    { // right
      if (balance > 0)
        s *= (1.0f - balance);
    }

    // Distortion if volume > 1.0
    if (volume > 1.0f)
    {
      if (s > 32767)
        s = 32767;
      if (s < -32768)
        s = -32768;
    }

    samples[i] = (int16_t)s;
  }

  // Send processed samples to DAC
  audio_out.write((uint8_t *)samples, length);
}

void setup()
{
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_BUILDIN, OUTPUT);
  analogWrite(LED_BUILDIN, min((uint8_t)(volume * 255 * 0.5), (uint8_t)255));

  Serial.println("ESP32 A2DP -> RAW DAC with FX");

  // Configure audio output
  auto cfg = audio_out.defaultConfig();
  cfg.channels = 2;
  cfg.sample_rate = 44100;
  cfg.bits_per_sample = 16;
  audio_out.begin(cfg);

  // Connect Bluetooth sink with our callback
  a2dp_sink.set_stream_reader(audio_callback, false);
  a2dp_sink.start("ESP32-DAC-Speaker");
}

void loop()
{
  bool pressed = (digitalRead(BUTTON_PIN) == LOW);
  unsigned long now = millis();

  if (pressed && !buttonPressed)
  {
    // Button just pressed
    buttonPressed = true;
    pressStart = now;
    lastStep = now;
  }

  if (pressed && buttonPressed)
  {
    // Button is being held
    unsigned long holdTime = now - pressStart;

    // Speed up volume decrease the longer it's held
    if (now - lastStep >= max((unsigned long int)50, 400 - holdTime / 5))
    { // faster over time
      volume -= 0.1f;
      if (volume < 0.0f)
        volume = 0.0f;
      Serial.printf("Volume DOWN (hold): %.1f\n", volume);
      lastStep = now;
      analogWrite(LED_BUILDIN, min((uint8_t)(volume * 255 * 0.5), (uint8_t)255));
    }
  }

  if (!pressed && buttonPressed)
  {
    // Button released
    unsigned long pressTime = now - pressStart;

    if (pressTime < 400)
    {
      // Short click → volume up
      volume += 0.1f;
      if (volume > 15.0f)
        volume = 15.0f;
      Serial.printf("Volume UP (click): %.1f\n", volume);
      analogWrite(LED_BUILDIN, min((uint8_t)(volume * 255 * 0.5), (uint8_t)255));
    }

    // Reset state
    buttonPressed = false;
  }
}