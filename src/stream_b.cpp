#include <Arduino.h>

/* * ESP32 TDM8 Simulator - STREAM B (Channels 9-16)
 * Mode: SLAVE (Receives BCLK and LRCLK from FPGA)
 */

const int BCLK_PIN = 18;
const int LRCLK_PIN = 19;
const int SDATA_PIN = 21;

// Pre-calculate bitmasks for registers
const uint32_t BCLK_MASK  = (1 << BCLK_PIN);
const uint32_t LRCLK_MASK = (1 << LRCLK_PIN);
const uint32_t SDATA_MASK = (1 << SDATA_PIN);

// Dummy 24-bit data for Stream B
const uint32_t tdm_stream_b[8] = {
  0x093333, 0x0A4444, 0x0B5555, 0x0C6666, 
  0x0D7777, 0x0E8888, 0x0F9999, 0x100000
};

int frame_counter = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("\n--- ESP32 Stream B (Slave Mode) Booted ---");
  Serial.println("Waiting for FPGA BCLK and LRCLK...");

  pinMode(BCLK_PIN, INPUT);
  pinMode(LRCLK_PIN, INPUT);
  pinMode(SDATA_PIN, OUTPUT);
  GPIO.out_w1tc = SDATA_MASK; // Set SDATA LOW initially
}

void loop() {
  // 1. Frame Sync: Wait for LRCLK pulse from FPGA
  while ((GPIO.in & LRCLK_MASK) == 0); 

  // 2. Clock out 192 bits (8 slots * 24 bits)
  for (int slot = 0; slot < 8; slot++) {
    uint32_t current_data = tdm_stream_b[slot];

    // Left-justified, 24 bits, MSB first
    for (int bit = 23; bit >= 0; bit--) {
      
      // Wait for BCLK FALLING edge 
      while ((GPIO.in & BCLK_MASK) != 0); 

      // Output the current bit
      if ((current_data >> bit) & 0x01) {
        GPIO.out_w1ts = SDATA_MASK; // Set HIGH
      } else {
        GPIO.out_w1tc = SDATA_MASK; // Set LOW
      }

      // Wait for BCLK RISING edge (FPGA samples here)
      while ((GPIO.in & BCLK_MASK) == 0); 
    }
  }

  // 3. Serial Heartbeat Check
  // Only prints if the ESP32 successfully completes frames
  frame_counter++;
  if (frame_counter >= 96000) { // Prints roughly once per second at 96kHz
    Serial.println("Stream B Active: Receiving clocks, sending Channels 9-16.");
    frame_counter = 0; 
  }
}