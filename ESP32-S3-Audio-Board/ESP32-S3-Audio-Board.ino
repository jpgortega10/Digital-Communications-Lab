#include <Wire.h>
#include <driver/i2s.h>

// I2C 
#define I2C_SDA 11
#define I2C_SCL 10
#define ES8311_ADDR 0x18
#define TCA9555_ADDR 0x20

// I2S 
#define I2S_BCLK  13
#define I2S_LRCK  14
#define I2S_DOUT  16

// TCA9555 REGISTERS
#define REG_CONFIG_PORT0 0x06
#define REG_CONFIG_PORT1 0x07
#define REG_OUTPUT_PORT1 0x03

// Write I2C 
void i2c_write(uint8_t addr, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

// ===== Enable AMP =====
void enable_amp() {
  Serial.println("Enabling amplifier...");

  // Set pin 8 as output
  i2c_write(TCA9555_ADDR, REG_CONFIG_PORT1, 0b11111110);

  delay(10);

  // Set pin 8 HIGH
  i2c_write(TCA9555_ADDR, REG_OUTPUT_PORT1, 0b00000001);

  delay(50);
}

// ===== ES8311 =====
void es8311_write(uint8_t reg, uint8_t val) {
  i2c_write(ES8311_ADDR, reg, val);
}

void es8311_init() {
  Serial.println("Init ES8311...");

  es8311_write(0x00, 0x1F); delay(50); // reset
  es8311_write(0x01, 0x30);           // power
  es8311_write(0x0A, 0x00);           // I2S
  es8311_write(0x0B, 0x00);           // sample rate
  es8311_write(0x17, 0x88);           // DAC enable
  es8311_write(0x32, 0xFF);           // volume

  Serial.println("ES8311 ready");
}

// ===== I2S =====
void i2s_init() {
  i2s_config_t config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = 48000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = 0,
    .dma_buf_count = 8,
    .dma_buf_len = 64,
    .use_apll = false
  };

  i2s_pin_config_t pins = {
    .bck_io_num = I2S_BCLK,
    .ws_io_num = I2S_LRCK,
    .data_out_num = I2S_DOUT,
    .data_in_num = I2S_PIN_NO_CHANGE
  };

  i2s_driver_install(I2S_NUM_0, &config, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pins);

  Serial.println("I2S ready");
}

// ===== Tone =====
void playTone() {
  const int samples = 200;
  int16_t buffer[samples];

  for (int i = 0; i < samples; i++) {
    buffer[i] = 10000 * sin(2 * PI * i / samples);
  }

  size_t bytes_written;
  i2s_write(I2S_NUM_0, buffer, sizeof(buffer), &bytes_written, portMAX_DELAY);
}

void setup() {
  Serial.begin(115200);

  Wire.begin(I2C_SDA, I2C_SCL);

  enable_amp();     
  es8311_init();
  i2s_init();

  Serial.println("Speaker ready!");
}

void loop() {
  playTone();
}