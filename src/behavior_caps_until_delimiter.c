#define DT_DRV_COMPAT zmk_behavior_caps_until_delimiter

#include <zephyr/device.h>
#include <drivers/behavior.h>
#include <dt-bindings/zmk/keys.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>

struct caps_until_delimiter_data {
    bool active;
};

static int binding_pressed(struct zmk_behavior_binding *binding,
                           struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    struct caps_until_delimiter_data *data = dev->data;

    data->active = !data->active;
    return ZMK_BEHAVIOR_OPAQUE;
}

static int binding_released(struct zmk_behavior_binding *binding,
                            struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api caps_until_delimiter_api = {
    .binding_pressed = binding_pressed,
    .binding_released = binding_released,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};

#define CAPS_INST(n)                                                                                \
    static struct caps_until_delimiter_data caps_data_##n;                                         \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, &caps_data_##n, NULL, POST_KERNEL,                        \
                           CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &caps_until_delimiter_api);

DT_INST_FOREACH_STATUS_OKAY(CAPS_INST)

#define CAPS_DEV(n) DEVICE_DT_INST_GET(n),
static const struct device *const caps_devices[] = {DT_INST_FOREACH_STATUS_OKAY(CAPS_DEV)};

static int caps_keycode_listener(const zmk_event_t *eh) {
    struct zmk_keycode_state_changed *ev = as_zmk_keycode_state_changed(eh);
    if (ev == NULL || !ev->state || ev->usage_page != HID_USAGE_KEY) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    for (size_t i = 0; i < ARRAY_SIZE(caps_devices); i++) {
        struct caps_until_delimiter_data *data = caps_devices[i]->data;
        if (!data->active) {
            continue;
        }

        if (ev->keycode == ZMK_HID_USAGE_ID(SPACE) ||
            ev->keycode == ZMK_HID_USAGE_ID(RET) ||
            ev->keycode == ZMK_HID_USAGE_ID(KP_ENTER) ||
            ev->keycode == ZMK_HID_USAGE_ID(TAB)) {
            data->active = false;
        } else if (ev->keycode >= ZMK_HID_USAGE_ID(A) &&
                   ev->keycode <= ZMK_HID_USAGE_ID(Z)) {
            ev->implicit_modifiers |= MOD_LSFT;
        }
    }

    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(caps_until_delimiter, caps_keycode_listener);
ZMK_SUBSCRIPTION(caps_until_delimiter, zmk_keycode_state_changed);
