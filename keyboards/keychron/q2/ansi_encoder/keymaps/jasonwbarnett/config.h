#pragma once

/* Enable per-key tapping term overrides via get_tapping_term() */
#define TAPPING_TERM_PER_KEY

/* Hold tapped keys down for 17 ms. The default is about 1 ms, so games that
 * check the keyboard once per frame missed Escape when Caps was tapped. */
#define TAP_CODE_DELAY 17

/* Keep the volume knob as quick as before; it would otherwise use the 17 ms */
#define ENCODER_MAP_KEY_DELAY 0
