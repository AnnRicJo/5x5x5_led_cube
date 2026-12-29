#include <Arduino.h>
#include <SPI.h>
#include <EEPROM.h>

// --- Pin Definitions ---
const uint8_t PIN_LATCH = 10; // SS (RCLK on 74HC595)
// Pin 11 (MOSI/SER) and Pin 13 (SCK/SRCLK) are driven by SPI hardware

// 3D Frame Buffer: 5 layers, each storing a 25-bit column mask (bits 0..24)
volatile uint32_t cubeBuffer[5] = {0};
volatile uint8_t currentLayer = 0;

// EEPROM storage address for pattern cycle tracking
const int EEPROM_ADDR = 0;
const uint8_t TOTAL_PATTERNS = 8;
uint8_t currentPattern = 0;

// ================================================================
// Core Drawing & Buffer Primitives
// ================================================================

void clearCube() {
  for (uint8_t i = 0; i < 5; i++) {
    cubeBuffer[i] = 0;
  }
}

void setVoxel(int8_t x, int8_t y, int8_t z, bool state = true) {
  if (x < 0 || x >= 5 || y < 0 || y >= 5 || z < 0 || z >= 5) return;
  
  uint8_t colBit = y * 5 + x;
  if (state) {
    cubeBuffer[z] |= ((uint32_t)1 << colBit);
  } else {
    cubeBuffer[z] &= ~((uint32_t)1 << colBit);
  }
}

// Draw a 3D straight line between two integer coordinates
void drawLine(int8_t x0, int8_t y0, int8_t z0, int8_t x1, int8_t y1, int8_t z1) {
  int8_t dx = abs(x1 - x0);
  int8_t dy = abs(y1 - y0);
  int8_t dz = abs(z1 - z0);
  int8_t sx = (x0 < x1) ? 1 : -1;
  int8_t sy = (y0 < y1) ? 1 : -1;
  int8_t sz = (z0 < z1) ? 1 : -1;
  int8_t dm = max(dx, max(dy, dz));
  int8_t i = dm;
  int8_t x = x0, y = y0, z = z0;
  int8_t x_err = dm / 2, y_err = dm / 2, z_err = dm / 2;

  for (; i >= 0; i--) {
    setVoxel(x, y, z, true);
    x_err -= dx;
    if (x_err < 0) { x_err += dm; x += sx; }
    y_err -= dy;
    if (y_err < 0) { y_err += dm; y += sy; }
    z_err -= dz;
    if (z_err < 0) { z_err += dm; z += sz; }
  }
}

// ================================================================
// Hardware Timer1 ISR (Multiplexing Engine @ 500 Hz)
// ================================================================
ISR(TIMER1_COMPA_vect) {
  uint32_t packet = cubeBuffer[currentLayer] & 0x01FFFFFF; // Columns: Bits 0..24
  
  // Layer bits: Bits 25..29
  uint8_t layerBitIndex = 25 + currentLayer;
  packet |= ((uint32_t)1 << layerBitIndex);

  PORTB &= ~_BV(PB2); // digitalWrite(PIN_LATCH, LOW);

  SPI.transfer((uint8_t)(packet >> 24)); // Bits 31..24 (IC 4)
  SPI.transfer((uint8_t)(packet >> 16)); // Bits 23..16 (IC 3)
  SPI.transfer((uint8_t)(packet >> 8));  // Bits 15..8  (IC 2)
  SPI.transfer((uint8_t)(packet & 0xFF));// Bits 7..0   (IC 1)

  PORTB |= _BV(PB2);  // digitalWrite(PIN_LATCH, HIGH);

  currentLayer = (currentLayer + 1) % 5;
}

// ================================================================
// Existing Patterns (Continuous Infinite Loop Mode)
// ================================================================

// 1. Concentric Radial Wave
void loopConcentricRipple() {
  float t = 0.0;
  while (true) {
    clearCube();
    for (int8_t x = 0; x < 5; x++) {
      for (int8_t y = 0; y < 5; y++) {
        float dx = x - 2.0;
        float dy = y - 2.0;
        float dist = sqrt(dx * dx + dy * dy);
        float targetZ = 2.0 + 1.8 * sin(2.2 * dist - t);
        setVoxel(x, y, round(targetZ), true);
      }
    }
    t += 0.25;
    delay(30);
  }
}

// 2. Breathing 3D Sphere
void loopBreathingSphere() {
  float t = 0.0;
  while (true) {
    clearCube();
    float radius = 1.3 + 1.25 * sin(t);
    for (int8_t x = 0; x < 5; x++) {
      for (int8_t y = 0; y < 5; y++) {
        for (int8_t z = 0; z < 5; z++) {
          float dx = x - 2.0;
          float dy = y - 2.0;
          float dz = z - 2.0;
          float dist = sqrt(dx * dx + dy * dy + dz * dz);
          if (fabs(dist - radius) <= 0.55) {
            setVoxel(x, y, z, true);
          }
        }
      }
    }
    t += 0.18;
    delay(40);
  }
}

// 3. Spinning 3D Helix / Radar Sheet
void loopSpinningSheet() {
  float angle = 0.0;
  while (true) {
    clearCube();
    float nx = -sin(angle);
    float ny = cos(angle);
    for (int8_t x = 0; x < 5; x++) {
      for (int8_t y = 0; y < 5; y++) {
        float dist = fabs((x - 2.0) * nx + (y - 2.0) * ny);
        if (dist <= 0.55) {
          for (int8_t z = 0; z < 5; z++) {
            setVoxel(x, y, z, true);
          }
        }
      }
    }
    angle += 0.15;
    delay(30);
  }
}

// 4. Volumetric Rain / Meteor Shower
void loopRain() {
  while (true) {
    for (int8_t z = 0; z < 4; z++) {
      cubeBuffer[z] = cubeBuffer[z + 1];
    }
    cubeBuffer[4] = 0;

    uint8_t drops = random(1, 3);
    for (uint8_t i = 0; i < drops; i++) {
      setVoxel(random(0, 5), random(0, 5), 4, true);
    }
    delay(90);
  }
}

// ================================================================
// New Patterns
// ================================================================

// 5. Expanding & Shrinking Wireframe Cube
void loopWireframeBox() {
  while (true) {
    // Expand from 1x1x1 core to 5x5x5 perimeter and shrink back
    for (int8_t s = 0; s <= 2; s++) {
      clearCube();
      int8_t minC = 2 - s;
      int8_t maxC = 2 + s;

      // Draw the 12 edges of the 3D bounding box
      drawLine(minC, minC, minC, maxC, minC, minC);
      drawLine(maxC, minC, minC, maxC, maxC, minC);
      drawLine(maxC, maxC, minC, minC, maxC, minC);
      drawLine(minC, maxC, minC, minC, minC, minC);

      drawLine(minC, minC, maxC, maxC, minC, maxC);
      drawLine(maxC, minC, maxC, maxC, maxC, maxC);
      drawLine(maxC, maxC, maxC, minC, maxC, maxC);
      drawLine(minC, maxC, maxC, minC, minC, maxC);

      drawLine(minC, minC, minC, minC, minC, maxC);
      drawLine(maxC, minC, minC, maxC, minC, maxC);
      drawLine(maxC, maxC, minC, maxC, maxC, maxC);
      drawLine(minC, maxC, minC, minC, maxC, maxC);

      delay(160);
    }
    for (int8_t s = 1; s > 0; s--) {
      clearCube();
      int8_t minC = 2 - s;
      int8_t maxC = 2 + s;

      drawLine(minC, minC, minC, maxC, minC, minC);
      drawLine(maxC, minC, minC, maxC, maxC, minC);
      drawLine(maxC, maxC, minC, minC, maxC, minC);
      drawLine(minC, maxC, minC, minC, minC, minC);

      drawLine(minC, minC, maxC, maxC, minC, maxC);
      drawLine(maxC, minC, maxC, maxC, maxC, maxC);
      drawLine(maxC, maxC, maxC, minC, maxC, maxC);
      drawLine(minC, maxC, maxC, minC, minC, maxC);

      drawLine(minC, minC, minC, minC, minC, maxC);
      drawLine(maxC, minC, minC, maxC, minC, maxC);
      drawLine(maxC, maxC, minC, maxC, maxC, maxC);
      drawLine(minC, maxC, minC, minC, maxC, maxC);

      delay(160);
    }
  }
}

// 6. 3D Sinusoidal Vortex / Double Helix Strand
void loopSinusoidalVortex() {
  float offset = 0.0;
  while (true) {
    clearCube();
    for (int8_t z = 0; z < 5; z++) {
      float phase = offset + (z * 0.9);
      
      // Strand 1
      int8_t x1 = round(2.0 + 1.9 * cos(phase));
      int8_t y1 = round(2.0 + 1.9 * sin(phase));
      setVoxel(x1, y1, z, true);

      // Strand 2 (180 degrees offset)
      int8_t x2 = round(2.0 + 1.9 * cos(phase + 3.14159));
      int8_t y2 = round(2.0 + 1.9 * sin(phase + 3.14159));
      setVoxel(x2, y2, z, true);
    }
    offset += 0.22;
    delay(45);
  }
}

// 7. 3D Bouncing Kinetic Ball (Ping-Pong with vector reflection)
void loopBouncingBall() {
  float px = 1.0, py = 2.0, pz = 3.0;
  float vx = 0.18, vy = 0.23, vz = 0.15;

  while (true) {
    clearCube();
    
    // Core voxel
    int8_t ix = round(px);
    int8_t iy = round(py);
    int8_t iz = round(pz);
    setVoxel(ix, iy, iz, true);

    // Minor cross halo around ball for volume
    setVoxel(ix + 1, iy, iz, true);
    setVoxel(ix - 1, iy, iz, true);
    setVoxel(ix, iy + 1, iz, true);
    setVoxel(ix, iy - 1, iz, true);
    setVoxel(ix, iy, iz + 1, true);
    setVoxel(ix, iy, iz - 1, true);

    px += vx;
    py += vy;
    pz += vz;

    // Bounce off walls (0 to 4 range)
    if (px <= 0.2 || px >= 3.8) vx = -vx;
    if (py <= 0.2 || py >= 3.8) vy = -vy;
    if (pz <= 0.2 || pz >= 3.8) vz = -vz;

    delay(35);
  }
}

// 8. Axis-Aligned Scanning Sheet (X -> Y -> Z ping-pong)
void loopPlaneScanner() {
  while (true) {
    // Scan Z axis (horizontal sheets)
    for (int8_t z = 0; z < 5; z++) {
      clearCube();
      for (int8_t x = 0; x < 5; x++)
        for (int8_t y = 0; y < 5; y++)
          setVoxel(x, y, z, true);
      delay(70);
    }
    for (int8_t z = 3; z >= 1; z--) {
      clearCube();
      for (int8_t x = 0; x < 5; x++)
        for (int8_t y = 0; y < 5; y++)
          setVoxel(x, y, z, true);
      delay(70);
    }

    // Scan X axis (vertical sagittal sheets)
    for (int8_t x = 0; x < 5; x++) {
      clearCube();
      for (int8_t y = 0; y < 5; y++)
        for (int8_t z = 0; z < 5; z++)
          setVoxel(x, y, z, true);
      delay(70);
    }
    for (int8_t x = 3; x >= 1; x--) {
      clearCube();
      for (int8_t y = 0; y < 5; y++)
        for (int8_t z = 0; z < 5; z++)
          setVoxel(x, y, z, true);
      delay(70);
    }
  }
}

// ================================================================
// Setup & Pattern Dispatcher
// ================================================================
void setup() {
  pinMode(PIN_LATCH, OUTPUT);
  digitalWrite(PIN_LATCH, HIGH);

  // Initialize hardware SPI (MOSI = D11, SCK = D13)
  SPI.begin();
  SPI.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));

  clearCube();

  // Read previous pattern from EEPROM, advance to next, and save
  currentPattern = EEPROM.read(EEPROM_ADDR);
  if (currentPattern >= TOTAL_PATTERNS) {
    currentPattern = 0; // Guard against blank/uninitialized EEPROM (0xFF)
  }
  uint8_t nextPattern = (currentPattern + 1) % TOTAL_PATTERNS;
  EEPROM.update(EEPROM_ADDR, nextPattern);

  // Configure Timer1 for 500 Hz CTC mode
  cli();
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1  = 0;
  OCR1A  = 499;
  TCCR1B |= (1 << WGM12);
  TCCR1B |= (1 << CS11) | (1 << CS10); // Prescaler 64
  TIMSK |= (1 << OCIE1A)7;
  sei();
}

void loop() {
  // Dispatches into an infinite loop for the selected pattern
  switch (currentPattern) {
    case 0: loopConcentricRipple(); break;
    case 1: loopBreathingSphere();  break;
    case 2: loopSpinningSheet();    break;
    case 3: loopRain();             break;
    case 4: loopWireframeBox();     break;
    case 5: loopSinusoidalVortex(); break;
    case 6: loopBouncingBall();     break;
    case 7: loopPlaneScanner();     break;
  }
}