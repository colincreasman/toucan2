#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>

#define LOG_MODULE_DECLARE(...)
#define LOG_ERR(...) errors++
#define LOG_WRN(...)
#define LOG_INF(...)
#define DT_NODELABEL(name) #name
#define DEVICE_DT_NAME(name) (name)
#define BT_CLR_CMD 0
#define ARRAY_SIZE(array) (sizeof(array) / sizeof((array)[0]))
struct zmk_behavior_binding {
    const char *behavior_dev;
    uint32_t param1, param2, local_id;
};
static uint32_t map[42];
static struct zmk_behavior_binding bindings[42];
static unsigned writes, saves, errors;
static int fail_at = -1;
static int zmk_physical_layouts_get_selected_to_stock_position_map(const uint32_t **out) {
    *out = map;
    return 42;
}
static const struct zmk_behavior_binding *zmk_keymap_get_layer_binding_at_idx(uint8_t layer,
                                                                           uint8_t index) {
    assert(layer == 3);
    return &bindings[index];
}
static int zmk_keymap_set_layer_binding_at_idx(uint8_t layer, uint8_t index,
                                              struct zmk_behavior_binding binding) {
    assert(layer == 3);
    if (index == fail_at) {
        fail_at = -1;
        return -EIO;
    }
    bindings[index] = binding;
    writes++;
    return 0;
}
static int zmk_keymap_save_changes(void) { saves++; return 0; }
static int settings_load_subtree(const char *name) {
    assert(strcmp(name, "keymap") == 0);
    return 0;
}
#include "../src/toucan_maintenance_migration.c"

static void migrated_layout(void) {
    writes = saves = errors = 0;
    for (int i = 0; i < 42; i++) {
        map[i] = i;
        bindings[i] = (struct zmk_behavior_binding){"trans", 0, 0, 4};
    }
    // What the old SYS migration saved on layer 3 before MED was removed.
    bindings[2] = (struct zmk_behavior_binding){"os_mode", 1, 0, 2};
    bindings[19] = (struct zmk_behavior_binding){"none", 0, 0, 3};
    bindings[20] = (struct zmk_behavior_binding){"bt", BT_CLR_CMD, 0, 1};
    bindings[31] = (struct zmk_behavior_binding){"os_mode", 0, 0, 2};
}

static void assert_transparent(int index) {
    assert(strcmp(bindings[index].behavior_dev, "trans") == 0 && bindings[index].local_id == 4);
}

int main(void) {
    migrated_layout();
    assert(toucan_maintenance_migrate() == 0);
    assert(writes == 4 && saves == 1);
    assert_transparent(2);
    assert_transparent(19);
    assert_transparent(20);
    assert_transparent(31);
    assert(toucan_maintenance_migrate() == 0 && writes == 4 && saves == 1);

    // Default trackpad layer: nothing to clean up.
    migrated_layout();
    bindings[2] = bindings[19] = bindings[20] = bindings[31] = bindings[13];
    assert(toucan_maintenance_migrate() == 0 && writes == 0 && saves == 0);

    // A user's own trackpad customization is kept.
    migrated_layout();
    bindings[2] = (struct zmk_behavior_binding){"user_macro", 7, 0, 9};
    assert(toucan_maintenance_migrate() == 0 && writes == 3 && saves == 1);
    assert(strcmp(bindings[2].behavior_dev, "user_macro") == 0);
    assert_transparent(20);

    // A customized reference key means the layer is not the default; leave it.
    migrated_layout();
    bindings[13] = (struct zmk_behavior_binding){"custom", 13, 0, 5};
    assert(toucan_maintenance_migrate() == 0 && writes == 0 && saves == 0);

    // A failed write rolls back what was already reset.
    migrated_layout();
    fail_at = 20;
    assert(toucan_maintenance_migrate() == -EIO);
    assert(saves == 0 && errors == 1);
    assert(strcmp(bindings[2].behavior_dev, "os_mode") == 0);
    assert(strcmp(bindings[19].behavior_dev, "none") == 0);

    // An alternate visual key order must still clean physical W.
    migrated_layout();
    struct zmk_behavior_binding temporary = bindings[2];
    bindings[2] = bindings[10]; bindings[10] = temporary;
    map[2] = 10; map[10] = 2;
    assert(toucan_maintenance_migrate() == 0);
    assert_transparent(10);
    assert(strcmp(bindings[2].behavior_dev, "trans") == 0);
    puts("PASS: stale maintenance keys reset on the trackpad layer, custom keys kept, rollback, layout map");
    return 0;
}
