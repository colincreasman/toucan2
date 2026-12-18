/*
 * Copyright (c) 2026 Colin Creasman
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <string.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>
#include <zephyr/settings/settings.h>
#include <zmk/behavior.h>
#include <zmk/keymap.h>
#include <zmk/physical_layouts.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

// Studio bindings survive flashing and are keyed by layer index. The old
// maintenance migration saved W/J/K/M on layer 3, which became the trackpad
// click layer when the unused MED layer was removed. Reset those stale
// Bluetooth/OS bindings to the trackpad layer's transparent default so a
// trackpad touch cannot clear Bluetooth or switch OS mode. Any other saved
// bindings, pairing and per-host OS settings are left alone.
#define TOUCAN_PTR_LAYER 3

static bool stale_maintenance_binding(const struct zmk_behavior_binding *binding) {
    const char *stale[] = {DEVICE_DT_NAME(DT_NODELABEL(bt)),
                           DEVICE_DT_NAME(DT_NODELABEL(os_mode)),
                           DEVICE_DT_NAME(DT_NODELABEL(none))};
    for (size_t i = 0; i < ARRAY_SIZE(stale); i++) {
        if (binding->behavior_dev != NULL && strcmp(binding->behavior_dev, stale[i]) == 0) {
            return true;
        }
    }
    return false;
}

int toucan_maintenance_migrate(void) {
    // This work runs after the Toucan settings commit. Taking the settings
    // lock waits out the full boot load, including keymap local-ID resolution
    // and the selected physical layout, regardless of handler commit order.
    int loaded = settings_load_subtree("keymap");
    if (loaded < 0) {
        LOG_ERR("Cannot load saved maintenance bindings: %d", loaded);
        return loaded;
    }
    const uint32_t *map;
    int len = zmk_physical_layouts_get_selected_to_stock_position_map(&map);
    if (len < 0) {
        LOG_ERR("Cannot read maintenance key position map: %d", len);
        return len;
    }
    // W, J, K, M, then A, whose trackpad-layer binding is the transparent default.
    static const uint8_t positions[] = {2, 19, 20, 31, 13};
    uint8_t indices[ARRAY_SIZE(positions)];
    struct zmk_behavior_binding current[ARRAY_SIZE(positions)];
    for (size_t p = 0; p < ARRAY_SIZE(positions); p++) {
        int idx;
        for (idx = 0; idx < len && map[idx] != positions[p]; idx++) {}
        if (idx == len) {
            LOG_WRN("Maintenance cleanup skipped: position %u is not in the selected layout",
                    positions[p]);
            return 0;
        }
        indices[p] = idx;
        const struct zmk_behavior_binding *binding =
            zmk_keymap_get_layer_binding_at_idx(TOUCAN_PTR_LAYER, indices[p]);
        if (binding == NULL) {
            LOG_ERR("Cannot read trackpad binding at position %u", positions[p]);
            return -EINVAL;
        }
        current[p] = *binding;
    }
    const struct zmk_behavior_binding transparent = current[4];
    if (transparent.behavior_dev == NULL ||
        strcmp(transparent.behavior_dev, DEVICE_DT_NAME(DT_NODELABEL(trans))) != 0) {
        return 0; // The trackpad layer was customized; leave it alone.
    }
    size_t written = 0;
    for (size_t p = 0; p < 4; p++) {
        if (!stale_maintenance_binding(&current[p])) {
            continue;
        }
        // Reuse the loaded binding struct so behavior/local-ID fields stay valid.
        int err = zmk_keymap_set_layer_binding_at_idx(TOUCAN_PTR_LAYER, indices[p], transparent);
        if (err < 0) {
            LOG_ERR("Cannot reset trackpad binding at position %u: %d", positions[p], err);
            // Restore in-memory bindings rather than leave a partial cleanup.
            for (size_t i = 0; i < p; i++) {
                if (!stale_maintenance_binding(&current[i])) {
                    continue;
                }
                int restore =
                    zmk_keymap_set_layer_binding_at_idx(TOUCAN_PTR_LAYER, indices[i], current[i]);
                if (restore < 0) {
                    LOG_ERR("Cannot restore trackpad position %u: %d", positions[i], restore);
                }
            }
            return err;
        }
        written++;
    }
    if (written == 0) {
        return 0;
    }
    int err = zmk_keymap_save_changes();
    if (err < 0) {
        LOG_ERR("Trackpad cleanup applied but not saved: %d", err);
        return err;
    }
    LOG_INF("Reset %u stale maintenance keys on the trackpad layer", (unsigned)written);
    return 0;
}
