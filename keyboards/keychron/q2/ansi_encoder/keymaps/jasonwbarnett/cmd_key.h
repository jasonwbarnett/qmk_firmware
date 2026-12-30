#pragma once
/*
 * Command key behaviour for Linux, active only while the side switch is on
 * Windows (WIN_BASE). There, the Command keys send Right Ctrl, which no other
 * key sends, so xremap on the computer can tell Cmd from real Ctrl.
 *
 * The few combos that COSMIC itself needs are sent as Super instead:
 *   Cmd+Space      -> Super+Space (launcher)
 *   Cmd+Tab        -> Super+Tab, holding Super until Cmd is released
 *   Caps, then Cmd -> Super (see _NAV); Caps+Cmd+Y -> Super+Y (tiling)
 */
const key_override_t *key_overrides[] = {
    &ko_make_with_layers(MOD_BIT(KC_RCTL), KC_SPC, G(KC_SPC), 1UL << WIN_BASE),
};

static bool cmd_tab_active = false;

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    const bool linux_mode = default_layer_state & (1UL << WIN_BASE);

    switch (keycode) {
        case KC_TAB:
            if (record->event.pressed && linux_mode && (get_mods() & MOD_BIT(KC_RCTL))) {
                unregister_mods(MOD_BIT(KC_RCTL));
                register_mods(MOD_BIT(KC_LGUI));
                cmd_tab_active = true;
            }
            break;
        case KC_RCTL:
            if (!record->event.pressed && cmd_tab_active) {
                unregister_mods(MOD_BIT(KC_LGUI));
                cmd_tab_active = false;
            }
            break;
        case KC_HOME:
            /* On _NAV, Y is Home; with Super held, send the letter instead */
            if (record->event.pressed && linux_mode && IS_LAYER_ON(_NAV) && (get_mods() & MOD_MASK_GUI)) {
                tap_code(KC_Y);
                return false;
            }
            break;
    }
    return true;
}
