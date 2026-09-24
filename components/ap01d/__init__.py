import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor, sensor
from esphome.const import (
    CONF_ID,
    DEVICE_CLASS_MOTION,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
)

AUTO_LOAD = ["binary_sensor", "sensor", "ap01d_core"]

CODEOWNERS = ["@akamatis"]

ap01d_ns = cg.esphome_ns.namespace("ap01d")
AP01DComponent = ap01d_ns.class_("AP01DComponent", cg.PollingComponent)

CONF_DIRECT_LINK_PIN = "direct_link_pin"
CONF_SERIN_PIN = "serin_pin"
CONF_MOTION_THRESHOLD = "motion_threshold"
CONF_REQUIRED_HITS = "required_hits"
CONF_MOTION_HOLD = "motion_hold"

CONF_MOTION = "motion"
CONF_PIR_BPF = "pir_bpf"
CONF_ADC_RAW = "adc_raw"
CONF_CONFIG_OK = "config_ok"

CONF_PYQ_THRESHOLD = "pyq_threshold"
CONF_BLIND_TIME = "blind_time"
CONF_PULSE_COUNTER = "pulse_counter"
CONF_WINDOW_TIME = "window_time"
CONF_HPF_CUTOFF = "hpf_cutoff"
CONF_COUNT_MODE = "count_mode"

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(AP01DComponent),

        cv.Required(CONF_DIRECT_LINK_PIN): cv.int_range(min=0, max=48),
        cv.Required(CONF_SERIN_PIN): cv.int_range(min=0, max=48),

        cv.Optional(CONF_MOTION_THRESHOLD, default=100): cv.int_range(min=1, max=8191),
        cv.Optional(CONF_REQUIRED_HITS, default=2): cv.int_range(min=1, max=10),
        cv.Optional(CONF_MOTION_HOLD, default="2s"): cv.positive_time_period_milliseconds,

        cv.Optional(CONF_PYQ_THRESHOLD, default=32): cv.int_range(min=0, max=255),
        cv.Optional(CONF_BLIND_TIME, default=3): cv.int_range(min=0, max=15),
        cv.Optional(CONF_PULSE_COUNTER, default=0): cv.int_range(min=0, max=3),
        cv.Optional(CONF_WINDOW_TIME, default=0): cv.int_range(min=0, max=3),
        cv.Optional(CONF_HPF_CUTOFF, default=1): cv.int_range(min=0, max=1),
        cv.Optional(CONF_COUNT_MODE, default=0): cv.int_range(min=0, max=1),

        cv.Optional(CONF_MOTION): binary_sensor.binary_sensor_schema(
            device_class=DEVICE_CLASS_MOTION
        ),

        cv.Optional(CONF_CONFIG_OK): binary_sensor.binary_sensor_schema(
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC
        ),

        cv.Optional(CONF_PIR_BPF): sensor.sensor_schema(
            accuracy_decimals=0,
            state_class=STATE_CLASS_MEASUREMENT,
        ),

        cv.Optional(CONF_ADC_RAW): sensor.sensor_schema(
            accuracy_decimals=0,
            state_class=STATE_CLASS_MEASUREMENT,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
    }
).extend(cv.polling_component_schema("50ms"))


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    cg.add(var.set_direct_link_pin(config[CONF_DIRECT_LINK_PIN]))
    cg.add(var.set_serin_pin(config[CONF_SERIN_PIN]))

    cg.add(var.set_motion_threshold(config[CONF_MOTION_THRESHOLD]))
    cg.add(var.set_required_hits(config[CONF_REQUIRED_HITS]))
    cg.add(var.set_motion_hold_ms(config[CONF_MOTION_HOLD].total_milliseconds))

    cg.add(var.set_pyq_threshold(config[CONF_PYQ_THRESHOLD]))
    cg.add(var.set_blind_time(config[CONF_BLIND_TIME]))
    cg.add(var.set_pulse_counter(config[CONF_PULSE_COUNTER]))
    cg.add(var.set_window_time(config[CONF_WINDOW_TIME]))
    cg.add(var.set_hpf_cutoff(config[CONF_HPF_CUTOFF]))
    cg.add(var.set_count_mode(config[CONF_COUNT_MODE]))

    if CONF_MOTION in config:
        sens = await binary_sensor.new_binary_sensor(config[CONF_MOTION])
        cg.add(var.set_motion_binary_sensor(sens))

    if CONF_CONFIG_OK in config:
        sens = await binary_sensor.new_binary_sensor(config[CONF_CONFIG_OK])
        cg.add(var.set_config_ok_binary_sensor(sens))

    if CONF_PIR_BPF in config:
        sens = await sensor.new_sensor(config[CONF_PIR_BPF])
        cg.add(var.set_pir_bpf_sensor(sens))

    if CONF_ADC_RAW in config:
        sens = await sensor.new_sensor(config[CONF_ADC_RAW])
        cg.add(var.set_adc_raw_sensor(sens))
