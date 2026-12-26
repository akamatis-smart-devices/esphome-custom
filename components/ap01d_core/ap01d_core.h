#pragma once

#include <cstdint>
#include <optional>
#include "driver/gpio.h"

// Based on esphome-custom AP01D core at 33f255f065749f48be95ec8bd1ed29f33908c7d2.
struct AP01DCoreReading {
  uint32_t duration_us = 0;
  uint64_t raw_frame = 0;

  uint8_t status = 0;
  uint16_t adc_raw = 0;
  int16_t pir_bpf = 0;
  uint32_t config = 0;

  bool config_ok = false;
  bool instant_motion = false;
  bool motion = false;
};

class AP01DCore {
 public:
  AP01DCore();

  void set_direct_link_pin(uint8_t pin);
  void set_serin_pin(uint8_t pin);

  void set_motion_threshold(int16_t threshold);
  void set_required_hits(uint8_t hits);
  void set_motion_hold_ms(uint32_t hold_ms);

  void set_pyq_threshold(uint8_t value);
  void set_blind_time(uint8_t value);
  void set_pulse_counter(uint8_t value);
  void set_window_time(uint8_t value);
  void set_hpf_cutoff(uint8_t value);
  void set_count_mode(uint8_t value);

  void begin();

  // The return value describes frame validity. Motion is evaluated on every read.
  bool read(AP01DCoreReading &reading);

  uint32_t expected_config() const;

 private:
  gpio_num_t direct_link_pin_{GPIO_NUM_0};
  gpio_num_t serin_pin_{GPIO_NUM_0};

  uint32_t config_{0};

  int16_t motion_threshold_{100};
  uint8_t required_hits_{2};
  uint32_t motion_hold_ms_{2000};

  uint8_t motion_hits_{0};
  std::optional<uint64_t> last_motion_ms_;

  uint8_t pyq_threshold_{32};
  uint8_t blind_time_{3};
  uint8_t pulse_counter_{0};
  uint8_t window_time_{0};
  uint8_t hpf_cutoff_{1};
  uint8_t count_mode_{0};

  void build_config_();

  void direct_begin_();
  void direct_drive_high_();
  void direct_drive_low_();
  void direct_release_();
  bool direct_read_();

  void serin_begin_();
  void serin_low_();
  void serin_high_();

  void write_serin_bit_(bool bit);
  void write_config_25_(uint32_t config);

  bool read_bit_();
  uint64_t read_frame_40_(uint32_t &duration_us);

  static int16_t decode_signed_14_(uint16_t raw);
};
