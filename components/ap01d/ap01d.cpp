#include "ap01d.h"

#include "esphome/core/hal.h"

namespace esphome {
namespace ap01d {

static const char *const TAG = "ap01d";

void AP01DComponent::setup() {
  ESP_LOGCONFIG(TAG, "Setting up AP01D...");
  this->core_.begin();

  ESP_LOGCONFIG(TAG, "AP01D configured. Expected config: 0x%06" PRIX32,
                this->core_.expected_config());
}

void AP01DComponent::update() {
  AP01DCoreReading r;
  bool ok = this->core_.read(r);

  if (r.pir_bpf <= -7000 || r.pir_bpf >= 7000) {
    ESP_LOGW(TAG,
             "Extreme BPF: bpf=%d raw_bpf=0x%04X status=%u raw_frame=0x%010" PRIX64
             " config=0x%07" PRIX32 " config_ok=%s read_ok=%s duration=%u us ms=%" PRIu32,
             r.pir_bpf,
             r.adc_raw,
             r.status,
             r.raw_frame,
             r.config,
             YESNO(r.config_ok),
             YESNO(ok),
             r.duration_us,
             millis());
  }

  ESP_LOGV(TAG,
           "ok=%s, duration=%u us, status=%u, adc=%u, bpf=%d, config=0x%06" PRIX32
           ", config_ok=%s, instant_motion=%s, motion=%s",
           YESNO(ok),
           r.duration_us,
           r.status,
           r.adc_raw,
           r.pir_bpf,
           r.config,
           YESNO(r.config_ok),
           YESNO(r.instant_motion),
           YESNO(r.motion));

  if (this->motion_binary_sensor_ != nullptr) {
    this->motion_binary_sensor_->publish_state(ok && r.motion);
  }

  if (this->config_ok_binary_sensor_ != nullptr) {
    this->config_ok_binary_sensor_->publish_state(r.config_ok);
  }

  if (ok && r.config_ok && this->pir_bpf_sensor_ != nullptr) {
    this->pir_bpf_sensor_->publish_state(r.pir_bpf);
  }

  if (ok && r.config_ok && this->adc_raw_sensor_ != nullptr) {
    this->adc_raw_sensor_->publish_state(r.adc_raw);
  }
}

void AP01DComponent::dump_config() {
  ESP_LOGCONFIG(TAG, "AP01D:");
  ESP_LOGCONFIG(TAG, "  Expected config: 0x%06" PRIX32,
                this->core_.expected_config());
}

}  // namespace ap01d
}  // namespace esphome
