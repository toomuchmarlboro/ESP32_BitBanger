// Stream A: 8 channels, 24 bits per channel, left-justified, MSB first
#include <Arduino.h>

const int BCLK_PIN = 18;
const int LRCLK_PIN = 19;
const int SDATA_PIN = 21;

// Pre-calculate bitmasks for registers (Pins < 32)
const uint32_t BCLK_MASK  = (1 << BCLK_PIN);
const uint32_t LRCLK_MASK = (1 << LRCLK_PIN);
const uint32_t SDATA_MASK = (1 << SDATA_PIN);

// Dummy 24-bit data for Stream A (Channels 1 to 8)
const uint32_t tdm_stream_a[8] = {
  0x01AAAA, // Channel 1
  0x02BBBB, // Channel 2
  0x03CCCC, // Channel 3
  0x04DDDD, // Channel 4
  0x05EEEE, // Channel 5
  0x06FFFF, // Channel 6
  0x071111, // Channel 7
  0x082222  // Channel 8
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
    uint32_t current_data = tdm_stream_a[slot];

    // Left-justified, 24 bits, MSB first
    for (int bit = 23; bit >= 0; bit--) {
      
      // Wait for BCLK FALLING edge (Wait while BCLK is HIGH)
      while ((GPIO.in & BCLK_MASK) != 0); 

      // Output the current bit using Write 1 To Set (w1ts) or Write 1 To Clear (w1tc)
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