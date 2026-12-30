#define DT_DRV_COMPAT zmk_input_processor_mona2_switcher_reset

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>
#include <drivers/input_processor.h>
#include <zmk/behavior.h>
#include <zmk/behavior_queue.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/keymap.h>

#include <limits.h>

LOG_MODULE_DECLARE(mona2_live_trackball, CONFIG_ZMK_LOG_LEVEL);

struct mona2_switcher_reset_config {
    uint8_t cmd_layer;
    uint8_t ctrl_layer;
    uint32_t idle_reset_ms;
};

struct mona2_switcher_reset_data {
    struct k_work_delayable reset_work;
    const struct device *dev;
};

static void mona2_switcher_reset_work_handler(struct k_work *work) {
    struct k_work_delayable *dwork = k_work_delayable_from_work(work);
    struct mona2_switcher_reset_data *data =
        CONTAINER_OF(dwork, struct mona2_switcher_reset_data, reset_work);
    const struct mona2_switcher_reset_config *cfg = data->dev->config;

    bool cmd_active = zmk_keymap_layer_active(cfg->cmd_layer);
    bool ctrl_active = zmk_keymap_layer_active(cfg->ctrl_layer);
    if (!cmd_active && !ctrl_active) {
        return;
    }

#if DT_NODE_EXISTS(DT_NODELABEL(end_switcher))
    struct zmk_behavior_binding binding = {
        .behavior_dev = DEVICE_DT_NAME(DT_NODELABEL(end_switcher)),
        .param1 = 0,
        .param2 = 0,
    };
    struct zmk_behavior_binding_event event = {
        .position = INT32_MAX,
        .timestamp = k_uptime_get(),
#if IS_ENABLED(CONFIG_ZMK_SPLIT)
        .source = ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL,
#endif
    };
    zmk_behavior_queue_add(&event, binding, true, 0);
    zmk_behavior_queue_add(&event, binding, false, 0);
#else
    if (cmd_active) {
        zmk_keymap_layer_deactivate(cfg->cmd_layer);
    }
    if (ctrl_active) {
        zmk_keymap_layer_deactivate(cfg->ctrl_layer);
    }
#endif
}

static int mona2_switcher_reset_handle_event(const struct device *dev, struct input_event *event,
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

    const struct mona2_switcher_reset_config *cfg = dev->config;
    struct mona2_switcher_reset_data *data = dev->data;

    bool cmd_active = zmk_keymap_layer_active(cfg->cmd_layer);
    bool ctrl_active = zmk_keymap_layer_active(cfg->ctrl_layer);

    if (cmd_active) {
        if (event->code == INPUT_REL_X) {
            k_work_reschedule(&data->reset_work, K_MSEC(cfg->idle_reset_ms));
        } else {
            event->value = 0;
        }
    } else if (ctrl_active) {
        if (event->code == INPUT_REL_Y) {
            k_work_reschedule(&data->reset_work, K_MSEC(cfg->idle_reset_ms));
        } else {
            event->value = 0;
        }
    } else {
        k_work_reschedule(&data->reset_work, K_MSEC(cfg->idle_reset_ms));
    }

    return ZMK_INPUT_PROC_CONTINUE;
}

static int mona2_switcher_reset_init(const struct device *dev) {
    struct mona2_switcher_reset_data *data = dev->data;
    data->dev = dev;
    k_work_init_delayable(&data->reset_work, mona2_switcher_reset_work_handler);
    return 0;
}

static const struct zmk_input_processor_driver_api mona2_switcher_reset_api = {
    .handle_event = mona2_switcher_reset_handle_event,
};

#define MONA2_SWITCHER_RESET_INST(n)                                                                \
    static struct mona2_switcher_reset_data mona2_switcher_reset_data_##n;                          \
    static const struct mona2_switcher_reset_config mona2_switcher_reset_cfg_##n = {                \
        .cmd_layer = DT_INST_PROP_OR(n, cmd_layer, 25),                                             \
        .ctrl_layer = DT_INST_PROP_OR(n, ctrl_layer, 26),                                           \
        .idle_reset_ms = DT_INST_PROP_OR(n, idle_reset_ms, 400),                                    \
    };                                                                                              \
    DEVICE_DT_INST_DEFINE(n, mona2_switcher_reset_init, NULL, &mona2_switcher_reset_data_##n,      \
                          &mona2_switcher_reset_cfg_##n, POST_KERNEL,                               \
                          CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &mona2_switcher_reset_api);

DT_INST_FOREACH_STATUS_OKAY(MONA2_SWITCHER_RESET_INST)
