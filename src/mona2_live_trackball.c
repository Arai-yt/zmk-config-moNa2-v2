#define DT_DRV_COMPAT zmk_input_processor_mona2_scaler

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/init.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/settings/settings.h>
#include <drivers/input_processor.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

LOG_MODULE_REGISTER(mona2_live_trackball, CONFIG_ZMK_LOG_LEVEL);

#define MONA2_PROFILE_COUNT 6
#define MONA2_MIN_SCALE 1
#define MONA2_MAX_SCALE 32
#define MONA2_TB_MAGIC 0x4D325442U
#define MONA2_TB_VERSION 1U

struct mona2_ratio {
    uint8_t mul;
    uint8_t div;
};

struct mona2_persisted_state {
    uint32_t magic;
    uint16_t version;
    uint16_t reserved;
    struct mona2_ratio global;
    struct mona2_ratio profiles[MONA2_PROFILE_COUNT];
};

struct mona2_runtime_state {
    struct mona2_ratio global;
    struct mona2_ratio profiles[MONA2_PROFILE_COUNT];
    int32_t rem[MONA2_PROFILE_COUNT][2];
    bool saved;
};

static const struct mona2_ratio mona2_default_global = {1, 1};
static const struct mona2_ratio mona2_default_profiles[MONA2_PROFILE_COUNT] = {
    {1, 1},   /* P0: Normal Pointer */
    {1, 16},  /* P1: Scroll (Layer 6) */
    {1, 12},  /* P2: Alternate Scroll (Layer 3) */
    {1, 3},   /* P3: Precision (Layer 2) */
    {1, 1},   /* P4: Media Gestures (Layer 20) */
    {1, 1},   /* P5: Navigation & Window Gestures */
};

static struct mona2_runtime_state tb_state = {
    .global = {1, 1},
    .profiles = {
        {1, 1},
        {1, 16},
        {1, 12},
        {1, 3},
        {1, 1},
        {1, 1},
    },
    .rem = {{0}},
    .saved = true,
};

struct mona2_scaler_config {
    uint8_t type;
    const uint16_t *codes;
    size_t num_codes;
    bool track_remainders;
};

static bool mona2_ratio_valid(uint8_t mul, uint8_t div) {
    return mul >= MONA2_MIN_SCALE && mul <= MONA2_MAX_SCALE &&
           div >= MONA2_MIN_SCALE && div <= MONA2_MAX_SCALE;
}

static void mona2_reset_defaults_locked(void) {
    tb_state.global = mona2_default_global;
    for (size_t i = 0; i < MONA2_PROFILE_COUNT; i++) {
        tb_state.profiles[i] = mona2_default_profiles[i];
        tb_state.rem[i][0] = 0;
        tb_state.rem[i][1] = 0;
    }
    tb_state.saved = true;
}

static int mona2_scaler_handle_event(const struct device *dev, struct input_event *event,
                                     uint32_t param1, uint32_t param2,
                                     struct zmk_input_processor_state *state) {
    ARG_UNUSED(param2);
    ARG_UNUSED(state);

    const struct mona2_scaler_config *cfg = dev->config;
    if (event->type != cfg->type || param1 >= MONA2_PROFILE_COUNT) {
        return ZMK_INPUT_PROC_CONTINUE;
    }

    int axis = -1;
    for (size_t i = 0; i < cfg->num_codes; i++) {
        if (cfg->codes[i] == event->code) {
            axis = (i < 2) ? (int)i : 0;
            break;
        }
    }
    if (axis < 0) {
        return ZMK_INPUT_PROC_CONTINUE;
    }

    unsigned int key = irq_lock();
    int64_t num = (int64_t)tb_state.global.mul * (int64_t)tb_state.profiles[param1].mul;
    int64_t den = (int64_t)tb_state.global.div * (int64_t)tb_state.profiles[param1].div;
    if (den <= 0) {
        den = 1;
    }

    int64_t scaled = (int64_t)event->value * num;
    if (cfg->track_remainders) {
        scaled += tb_state.rem[param1][axis];
    }
    int64_t out = scaled / den;
    if (cfg->track_remainders) {
        tb_state.rem[param1][axis] = (int32_t)(scaled - out * den);
    }
    event->value = (int32_t)out;
    irq_unlock(key);

    return ZMK_INPUT_PROC_CONTINUE;
}

static const struct zmk_input_processor_driver_api mona2_scaler_api = {
    .handle_event = mona2_scaler_handle_event,
};

#define MONA2_SCALER_INST(n)                                                                        \
    static const uint16_t mona2_codes_##n[] = DT_INST_PROP(n, codes);                               \
    static const struct mona2_scaler_config mona2_scaler_config_##n = {                             \
        .type = DT_INST_PROP(n, type),                                                              \
        .codes = mona2_codes_##n,                                                                   \
        .num_codes = DT_INST_PROP_LEN(n, codes),                                                    \
        .track_remainders = DT_INST_PROP_OR(n, track_remainders, false),                            \
    };                                                                                              \
    DEVICE_DT_INST_DEFINE(n, NULL, NULL, NULL, &mona2_scaler_config_##n, POST_KERNEL,               \
                          CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &mona2_scaler_api);

DT_INST_FOREACH_STATUS_OKAY(MONA2_SCALER_INST)

#if IS_ENABLED(CONFIG_SETTINGS)
static int mona2_tb_settings_set(const char *name, size_t len, settings_read_cb read_cb,
                                 void *cb_arg) {
    if (strcmp(name, "tb") != 0) {
        return -ENOENT;
    }
    struct mona2_persisted_state loaded;
    if (len != sizeof(loaded)) {
        return -EINVAL;
    }
    int rc = read_cb(cb_arg, &loaded, sizeof(loaded));
    if (rc < 0) {
        return rc;
    }
    if (loaded.magic != MONA2_TB_MAGIC || loaded.version != MONA2_TB_VERSION ||
        !mona2_ratio_valid(loaded.global.mul, loaded.global.div)) {
        return -EINVAL;
    }
    for (size_t i = 0; i < MONA2_PROFILE_COUNT; i++) {
        if (!mona2_ratio_valid(loaded.profiles[i].mul, loaded.profiles[i].div)) {
            return -EINVAL;
        }
    }

    unsigned int key = irq_lock();
    tb_state.global = loaded.global;
    for (size_t i = 0; i < MONA2_PROFILE_COUNT; i++) {
        tb_state.profiles[i] = loaded.profiles[i];
        tb_state.rem[i][0] = 0;
        tb_state.rem[i][1] = 0;
    }
    tb_state.saved = true;
    irq_unlock(key);

    return 0;
}

SETTINGS_STATIC_HANDLER_DEFINE(mona2_tb, "mona2", NULL, mona2_tb_settings_set, NULL, NULL);
#endif

#if DT_NODE_HAS_STATUS(DT_NODELABEL(mona2_tune_uart), okay) && IS_ENABLED(CONFIG_UART_INTERRUPT_DRIVEN)

static const struct device *const tune_uart = DEVICE_DT_GET(DT_NODELABEL(mona2_tune_uart));

#define MONA2_RX_BUF_SIZE 128
static char rx_isr_buf[MONA2_RX_BUF_SIZE];
static size_t rx_isr_len;
static char rx_work_buf[MONA2_RX_BUF_SIZE];
static atomic_t work_pending = ATOMIC_INIT(0);

static void mona2_uart_write_line(const char *line) {
    for (size_t i = 0; line[i] != '\0'; i++) {
        uart_poll_out(tune_uart, (unsigned char)line[i]);
    }
    uart_poll_out(tune_uart, '\n');
}

static void mona2_uart_send_state(void) {
    struct mona2_runtime_state snap;
    unsigned int key = irq_lock();
    snap = tb_state;
    irq_unlock(key);

    char out[192];
    snprintf(out, sizeof(out),
             "MONA2 STATE G=%u/%u P0=%u/%u P1=%u/%u P2=%u/%u P3=%u/%u P4=%u/%u P5=%u/%u SAVED=%d",
             snap.global.mul, snap.global.div,
             snap.profiles[0].mul, snap.profiles[0].div,
             snap.profiles[1].mul, snap.profiles[1].div,
             snap.profiles[2].mul, snap.profiles[2].div,
             snap.profiles[3].mul, snap.profiles[3].div,
             snap.profiles[4].mul, snap.profiles[4].div,
             snap.profiles[5].mul, snap.profiles[5].div,
             snap.saved ? 1 : 0);
    mona2_uart_write_line(out);
}

static void mona2_handle_command(char *cmd) {
    while (*cmd == ' ' || *cmd == '\t') {
        cmd++;
    }
    if (*cmd == '\0') {
        return;
    }

    if (strcmp(cmd, "MONA2 PING") == 0) {
        mona2_uart_write_line("MONA2 PONG v1");
        return;
    }
    if (strcmp(cmd, "MONA2 GET") == 0) {
        mona2_uart_send_state();
        return;
    }
    if (strcmp(cmd, "MONA2 SAVE") == 0) {
#if IS_ENABLED(CONFIG_SETTINGS)
        struct mona2_persisted_state payload;
        unsigned int key = irq_lock();
        payload.magic = MONA2_TB_MAGIC;
        payload.version = MONA2_TB_VERSION;
        payload.reserved = 0;
        payload.global = tb_state.global;
        for (size_t i = 0; i < MONA2_PROFILE_COUNT; i++) {
            payload.profiles[i] = tb_state.profiles[i];
        }
        irq_unlock(key);

        int rc = settings_save_one("mona2/tb", &payload, sizeof(payload));
        if (rc == 0) {
            key = irq_lock();
            tb_state.saved = true;
            irq_unlock(key);
            mona2_uart_write_line("MONA2 SAVED");
        } else {
            char err[64];
            snprintf(err, sizeof(err), "MONA2 ERR save_failed_%d", rc);
            mona2_uart_write_line(err);
        }
#else
        mona2_uart_write_line("MONA2 ERR settings_disabled");
#endif
        return;
    }
    if (strcmp(cmd, "MONA2 RESET") == 0) {
        unsigned int key = irq_lock();
        mona2_reset_defaults_locked();
        irq_unlock(key);
#if IS_ENABLED(CONFIG_SETTINGS)
        (void)settings_delete("mona2/tb");
#endif
        mona2_uart_send_state();
        return;
    }
    if (strncmp(cmd, "MONA2 SET ", 10) == 0) {
        char *p = cmd + 10;
        char *tok_slot = strtok(p, " \t");
        char *tok_mul = strtok(NULL, " \t");
        char *tok_div = strtok(NULL, " \t");
        if (!tok_slot || !tok_mul || !tok_div) {
            mona2_uart_write_line("MONA2 ERR bad_args");
            return;
        }
        long mul_l = strtol(tok_mul, NULL, 10);
        long div_l = strtol(tok_div, NULL, 10);
        if (mul_l < MONA2_MIN_SCALE || mul_l > MONA2_MAX_SCALE ||
            div_l < MONA2_MIN_SCALE || div_l > MONA2_MAX_SCALE) {
            mona2_uart_write_line("MONA2 ERR out_of_range");
            return;
        }
        uint8_t mul = (uint8_t)mul_l;
        uint8_t div = (uint8_t)div_l;

        if (strcmp(tok_slot, "G") == 0) {
            unsigned int key = irq_lock();
            tb_state.global.mul = mul;
            tb_state.global.div = div;
            for (size_t i = 0; i < MONA2_PROFILE_COUNT; i++) {
                tb_state.rem[i][0] = 0;
                tb_state.rem[i][1] = 0;
            }
            tb_state.saved = false;
            irq_unlock(key);
            char ok[48];
            snprintf(ok, sizeof(ok), "MONA2 OK G=%u/%u", mul, div);
            mona2_uart_write_line(ok);
            return;
        }

        char *endptr = NULL;
        long idx = strtol(tok_slot, &endptr, 10);
        if (endptr == tok_slot || *endptr != '\0' || idx < 0 || idx >= MONA2_PROFILE_COUNT) {
            mona2_uart_write_line("MONA2 ERR bad_slot");
            return;
        }

        unsigned int key = irq_lock();
        tb_state.profiles[idx].mul = mul;
        tb_state.profiles[idx].div = div;
        tb_state.rem[idx][0] = 0;
        tb_state.rem[idx][1] = 0;
        tb_state.saved = false;
        irq_unlock(key);

        char ok[48];
        snprintf(ok, sizeof(ok), "MONA2 OK %ld=%u/%u", idx, mul, div);
        mona2_uart_write_line(ok);
        return;
    }

    mona2_uart_write_line("MONA2 ERR unknown_cmd");
}

static void mona2_uart_work_handler(struct k_work *work) {
    ARG_UNUSED(work);
    char local[MONA2_RX_BUF_SIZE];
    memcpy(local, rx_work_buf, sizeof(local));
    local[MONA2_RX_BUF_SIZE - 1] = '\0';
    atomic_clear(&work_pending);
    mona2_handle_command(local);
}

static K_WORK_DEFINE(mona2_uart_work, mona2_uart_work_handler);

static void mona2_uart_cb(const struct device *dev, void *user_data) {
    ARG_UNUSED(user_data);
    while (uart_irq_update(dev) && uart_irq_rx_ready(dev)) {
        uint8_t byte;
        while (uart_fifo_read(dev, &byte, 1) == 1) {
            if (byte == '\n' || byte == '\r') {
                if (rx_isr_len > 0 && atomic_cas(&work_pending, 0, 1)) {
                    rx_isr_buf[rx_isr_len] = '\0';
                    memcpy(rx_work_buf, rx_isr_buf, rx_isr_len + 1);
                    k_work_submit(&mona2_uart_work);
                }
                rx_isr_len = 0;
            } else if (rx_isr_len < MONA2_RX_BUF_SIZE - 1) {
                rx_isr_buf[rx_isr_len++] = (char)byte;
            } else {
                rx_isr_len = 0;
            }
        }
    }
}

static int mona2_tune_uart_init(void) {
    if (!device_is_ready(tune_uart)) {
        LOG_WRN("mona2_tune_uart not ready");
        return 0;
    }
    uart_irq_callback_user_data_set(tune_uart, mona2_uart_cb, NULL);
    uart_irq_rx_enable(tune_uart);
    return 0;
}

SYS_INIT(mona2_tune_uart_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
#endif
