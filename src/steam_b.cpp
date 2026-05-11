#include <Arduino.h>
// Stream B: 8 channels, 24 bits per channel, left-justified, MSB first

const int BCLK_PIN = 18;
const int LRCLK_PIN = 19;
const int SDATA_PIN = 21;

// Pre-calculate bitmasks for registers (Pins < 32)
const uint32_t BCLK_MASK  = (1 << BCLK_PIN);
const uint32_t LRCLK_MASK = (1 << LRCLK_PIN);
const uint32_t SDATA_MASK = (1 << SDATA_PIN);

// Dummy 24-bit data for Stream B (Channels 9 to 16)
const uint32_t tdm_stream_b[8] = {
  0x093333, // Channel 9 
  0x0A4444, // Channel 10
  0x0B5555, // Channel 11
  0x0C6666, // Channel 12
  0x0D7777, // Channel 13
  0x0E8888, // Channel 14
  0x0F9999, // Channel 15
  0x100000  // Channel 16
};

void setup() {
  pinMode(BCLK_PIN, INPUT);
  pinMode(LRCLK_PIN, INPUT);
  pinMode(SDATA_PIN, OUTPUT);
  GPIO.out_w1tc = SDATA_MASK; // Set SDATA LOW initially
}

void loop() {
  // 1. Frame Sync: Wait for LRCLK pulse (marks slot 1 start)
  // Wait while LRCLK is LOW
  while ((GPIO.in & LRCLK_MASK) == 0); 

  // 2. Clock out 192 bits (8 slots * 24 bits)
  for (int slot = 0; slot < 8; slot++) {
    uint32_t current_data = tdm_stream_b[slot];

    // Left-justified, 24 bits, MSB first
    for (int bit = 23; bit >= 0; bit--) {
      
      // Wait for BCLK FALLING edge (Wait while BCLK is HIGH)
      while ((GPIO.in & BCLK_MASK) != 0); 

      // Output the current bit
      if ((current_data >> bit) & 0x01) {
        GPIO.out_w1ts = SDATA_MASK; // Set HIGH
      } else {
        GPIO.out_w1tc = SDATA_MASK; // Set LOW
      }

      // Wait for BCLK RISING edge (Wait while BCLK is LOW)
      // (The FPGA samples on this rising edge)
      while ((GPIO.in & BCLK_MASK) == 0); 
    }
  }
}