#include "ap01d_core.h"

#include <cstdlib>

#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"

namespace {

portMUX_TYPE ap01d_mux = portMUX_INITIALIZER_UNLOCKED;

constexpr uint16_t T_DS_US = 150;
constexpr uint16_t T_SETTLE_US = 4;
constexpr uint16_t T_UPDATE_US = 1500;

constexpr uint16_t T_SERIN_HOLD_US = 100;
constexpr uint16_t T_SERIN_LATCH_US = 800;
constexpr uint16_t T_CONFIG_READY_US = 3000;

inline void pyq_delay_us(uint32_t us) {
  esp_rom_delay_us(us);
}

inline uint32_t pyq_micros() {
  return static_cast<uint32_t>(esp_timer_get_time());
}

}  // namespace

AP01DCore::AP01DCore() = default;

void AP01DCore::set_direct_link_pin(uint8_t pin) {
  this->direct_link_pin_ = static_cast<gpio_num_t>(pin);
}

void AP01DCore::set_serin_pin(uint8_t pin) {
  this->serin_pin_ = static_cast<gpio_num_t>(pin);
}

void AP01DCore::set_motion_threshold(int16_t threshold) {
  this->motion_threshold_ = threshold;
}

void AP01DCore::set_required_hits(uint8_t hits) {
  this->required_hits_ = hits;
}

void AP01DCore::set_motion_hold_ms(uint32_t hold_ms) {
  this->motion_hold_ms_ = hold_ms;
}

void AP01DCore::set_pyq_threshold(uint8_t value) {
  this->pyq_threshold_ = value;
}

void AP01DCore::set_blind_time(uint8_t value) {
  this->blind_time_ = value;
}

void AP01DCore::set_pulse_counter(uint8_t value) {
  this->pulse_counter_ = value;
}

void AP01DCore::set_window_time(uint8_t value) {
  this->window_time_ = value;
}

void AP01DCore::set_hpf_cutoff(uint8_t value) {
  this->hpf_cutoff_ = value;
}

void AP01DCore::set_count_mode(uint8_t value) {
  this->count_mode_ = value;
}

void AP01DCore::begin() {
  this->direct_begin_();
  this->direct_drive_low_();

  this->serin_begin_();

  this->build_config_();
  this->write_config_25_(this->config_);
}

bool AP01DCore::read(AP01DCoreReading &reading) {
  uint32_t duration_us = 0;
  uint64_t frame = this->read_frame_40_(duration_us);

  reading.duration_us = duration_us;
  reading.raw_frame = frame;
  reading.status = (frame >> 39) & 0x01;
  reading.adc_raw = (frame >> 25) & 0x3FFF;
  reading.config = frame & 0x1FFFFFF;

  reading.config_ok = reading.config == this->config_;
  reading.pir_bpf = this->decode_signed_14_(reading.adc_raw);

  const bool valid_sample = reading.status == 1 && reading.config_ok;
  reading.instant_motion = valid_sample && std::abs(reading.pir_bpf) >= this->motion_threshold_;

  if (valid_sample) {
    if (reading.instant_motion) {
      if (this->motion_hits_ < this->required_hits_) {
        this->motion_hits_++;
      }
    } else {
      this->motion_hits_ = 0;
    }
  }

  // A bad frame cannot refresh the last hit, but the hold still expires.
  const uint64_t now_ms = esp_timer_get_time() / 1000ULL;
  if (valid_sample && this->motion_hits_ >= this->required_hits_) {
    this->last_motion_ms_ = now_ms;
  }

  reading.motion = this->last_motion_ms_.has_value() &&
                   now_ms - *this->last_motion_ms_ < this->motion_hold_ms_;

  return valid_sample;
}

uint32_t AP01DCore::expected_config() const {
  return this->config_;
}

void AP01DCore::build_config_() {
  this->config_ =
      (static_cast<uint32_t>(this->pyq_threshold_ & 0xFF) << 17) |
      (static_cast<uint32_t>(this->blind_time_ & 0x0F) << 13) |
      (static_cast<uint32_t>(this->pulse_counter_ & 0x03) << 11) |
      (static_cast<uint32_t>(this->window_time_ & 0x03) << 9) |
      (0UL << 7) |  // Operation Mode = Forced Readout
      (0UL << 5) |  // Signal Source = PIR BPF
      (2UL << 3) |  // Reserved, must be 2
      (static_cast<uint32_t>(this->hpf_cutoff_ & 0x01) << 2) |
      (0UL << 1) |
      (static_cast<uint32_t>(this->count_mode_ & 0x01) << 0);
}

void AP01DCore::direct_begin_() {
  gpio_reset_pin(this->direct_link_pin_);
  gpio_set_pull_mode(this->direct_link_pin_, GPIO_FLOATING);

  // Important: preload latch LOW before using output mode.
  gpio_set_level(this->direct_link_pin_, 0);

  this->direct_release_();
}

void AP01DCore::direct_drive_high_() {
  gpio_set_level(this->direct_link_pin_, 1);
  gpio_set_direction(this->direct_link_pin_, GPIO_MODE_OUTPUT);
}

void AP01DCore::direct_drive_low_() {
  gpio_set_level(this->direct_link_pin_, 0);
  gpio_set_direction(this->direct_link_pin_, GPIO_MODE_OUTPUT);
}

void AP01DCore::direct_release_() {
  gpio_set_direction(this->direct_link_pin_, GPIO_MODE_INPUT);
}

bool AP01DCore::direct_read_() {
  return gpio_get_level(this->direct_link_pin_) != 0;
}

void AP01DCore::serin_begin_() {
  gpio_reset_pin(this->serin_pin_);
  gpio_set_direction(this->serin_pin_, GPIO_MODE_OUTPUT);
  gpio_set_level(this->serin_pin_, 0);
}

void AP01DCore::serin_low_() {
  gpio_set_level(this->serin_pin_, 0);
}

void AP01DCore::serin_high_() {
  gpio_set_level(this->serin_pin_, 1);
}

void AP01DCore::write_serin_bit_(bool bit) {
  this->serin_low_();
  pyq_delay_us(1);

  this->serin_high_();
  pyq_delay_us(1);

  if (bit) {
    this->serin_high_();
  } else {
    this->serin_low_();
  }

  pyq_delay_us(T_SERIN_HOLD_US);
}

void AP01DCore::write_config_25_(uint32_t config) {
  this->direct_drive_low_();

  this->serin_low_();
  pyq_delay_us(T_SERIN_LATCH_US);

  for (int i = 24; i >= 0; i--) {
    bool bit = (config >> i) & 0x01;
    this->write_serin_bit_(bit);
  }

  this->serin_low_();
  pyq_delay_us(T_SERIN_LATCH_US);
  pyq_delay_us(T_CONFIG_READY_US);
}

bool AP01DCore::read_bit_() {
  this->direct_drive_high_();

  this->direct_release_();

  pyq_delay_us(T_SETTLE_US);

  bool bit = this->direct_read_();

  this->direct_drive_low_();

  return bit;
}

uint64_t AP01DCore::read_frame_40_(uint32_t &duration_us) {
  uint64_t frame = 0;

  this->direct_drive_high_();
  pyq_delay_us(T_DS_US);

  this->direct_drive_low_();

  uint32_t start = pyq_micros();

  portENTER_CRITICAL(&ap01d_mux);

  for (int i = 0; i < 40; i++) {
    bool bit = this->read_bit_();
    frame = (frame << 1) | (bit ? 1ULL : 0ULL);
  }

  portEXIT_CRITICAL(&ap01d_mux);

  duration_us = pyq_micros() - start;

  this->direct_drive_low_();
  pyq_delay_us(T_UPDATE_US);
  this->direct_release_();

  return frame;
}

int16_t AP01DCore::decode_signed_14_(uint16_t raw) {
  raw &= 0x3FFF;

  if (raw & 0x2000) {
    return static_cast<int16_t>(raw | 0xC000);
  }

  return static_cast<int16_t>(raw);
}
