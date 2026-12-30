#define DT_DRV_COMPAT zmk_input_processor_mona2_axis_lock

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <drivers/input_processor.h>

#include <stdlib.h>

LOG_MODULE_DECLARE(mona2_live_trackball, CONFIG_ZMK_LOG_LEVEL);

enum mona2_locked_axis {
    MONA2_AXIS_NONE = 0,
    MONA2_AXIS_X = 1,
    MONA2_AXIS_Y = 2,
};

struct mona2_axis_lock_config {
    int32_t lock_threshold;
    int64_t idle_reset_ms;
};

struct mona2_axis_lock_data {
    enum mona2_locked_axis locked;
    int32_t accum_x;
    int32_t accum_y;
    int64_t last_motion_ms;
    bool has_motion;
};

static int mona2_axis_lock_handle_event(const struct device *dev, struct input_event *event,
                                        uint32_t param1, uint32_t param2,
                                        struct zmk_input_processor_state *state) {
    ARG_UNUSED(param1);
    ARG_UNUSED(param2);
    ARG_UNUSED(state);

    if (event->type != INPUT_EV_REL ||
        (event->code != INPUT_REL_X && event->code != INPUT_REL_Y) ||
        event->value == 0) {
        return ZMK_INPUT_PROC_CONTINUE;
    }

    const struct mona2_axis_lock_config *cfg = dev->config;
    struct mona2_axis_lock_data *data = dev->data;

    unsigned int key = irq_lock();
    int64_t now = k_uptime_get();

    if (data->has_motion && (now - data->last_motion_ms >= cfg->idle_reset_ms)) {
        data->locked = MONA2_AXIS_NONE;
        data->accum_x = 0;
        data->accum_y = 0;
    }

    if (data->locked == MONA2_AXIS_NONE) {
        data->last_motion_ms = now;
        data->has_motion = true;

        if (event->code == INPUT_REL_X) {
            data->accum_x += event->value;
        } else {
            data->accum_y += event->value;
        }

        int32_t ax = abs(data->accum_x);
        int32_t ay = abs(data->accum_y);
        if (ax < cfg->lock_threshold && ay < cfg->lock_threshold) {
            event->value = 0;
        } else if (ay >= ax) {
            data->locked = MONA2_AXIS_Y;
            event->value = (event->code == INPUT_REL_Y) ? data->accum_y : 0;
            data->accum_x = 0;
            data->accum_y = 0;
        } else {
            data->locked = MONA2_AXIS_X;
            event->value = (event->code == INPUT_REL_X) ? data->accum_x : 0;
            data->accum_x = 0;
            data->accum_y = 0;
        }
    } else if (data->locked == MONA2_AXIS_Y) {
        if (event->code == INPUT_REL_Y) {
            data->last_motion_ms = now;
            data->has_motion = true;
        } else {
            event->value = 0;
        }
    } else {
        if (event->code == INPUT_REL_X) {
            data->last_motion_ms = now;
            data->has_motion = true;
        } else {
            event->value = 0;
        }
    }

    irq_unlock(key);
    return ZMK_INPUT_PROC_CONTINUE;
}

static const struct zmk_input_processor_driver_api mona2_axis_lock_api = {
    .handle_event = mona2_axis_lock_handle_event,
};

#define MONA2_AXIS_LOCK_INST(n)                                                                     \
    static struct mona2_axis_lock_data mona2_axis_lock_data_##n;                                    \
    static const struct mona2_axis_lock_config mona2_axis_lock_cfg_##n = {                          \
        .lock_threshold = DT_INST_PROP_OR(n, lock_threshold, 3),                                    \
        .idle_reset_ms = DT_INST_PROP_OR(n, idle_reset_ms, 220),                                    \
    };                                                                                              \
    DEVICE_DT_INST_DEFINE(n, NULL, NULL, &mona2_axis_lock_data_##n, &mona2_axis_lock_cfg_##n,     \
                          POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &mona2_axis_lock_api);

DT_INST_FOREACH_STATUS_OKAY(MONA2_AXIS_LOCK_INST)
