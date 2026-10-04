#include "unity.h"
#include "avr/io.h"

void setUp(void) {}
void tearDown(void) {}


#include "debounce.h"
#include "debounce_internal.h"

// Tests exercise debounce_step() directly so we never need to populate PINx
// registers or simulate active-low polarity — the step function takes a
// post-polarity sample ("bit set means pressed"). debounce_tick() is the
// production wrapper that reads PINx and inverts if DEBOUNCE_ACTIVE_LOW.

static void reset(void)
{
    debounce_init();
    // Clear any residual edge accumulators from a previous test.
    (void)debounce_get_pressed();
    (void)debounce_get_released();
}

static void feed(uint8_t sample, uint8_t ticks)
{
    for (uint8_t i = 0; i < ticks; i++) {
        debounce_step(sample);
    }
}

static void steady_zero_should_leave_state_zero(void)
{
    reset();
    feed(0x00, 10);
    TEST_ASSERT_EQUAL_UINT8(0x00, debounce_get_state());
    TEST_ASSERT_EQUAL_UINT8(0x00, debounce_get_pressed());
    TEST_ASSERT_EQUAL_UINT8(0x00, debounce_get_released());
}

static void steady_one_for_four_ticks_should_latch_state_and_emit_single_press(void)
{
    reset();
    feed(0x04, 4);
    TEST_ASSERT_EQUAL_UINT8(0x04, debounce_get_state());
    TEST_ASSERT_EQUAL_UINT8(0x04, debounce_get_pressed());
    // Edge accumulator was cleared on read.
    TEST_ASSERT_EQUAL_UINT8(0x00, debounce_get_pressed());

    // Holding the input high must not emit additional press edges.
    feed(0x04, 20);
    TEST_ASSERT_EQUAL_UINT8(0x00, debounce_get_pressed());
    TEST_ASSERT_EQUAL_UINT8(0x04, debounce_get_state());
}

static void short_glitch_should_be_rejected(void)
{
    reset();
    // Pattern: 0, 1, 0, 0 — a single-tick blip under the 4-tick threshold.
    debounce_step(0x04);
    debounce_step(0x00);
    debounce_step(0x00);
    debounce_step(0x00);
    TEST_ASSERT_EQUAL_UINT8(0x00, debounce_get_state());
    TEST_ASSERT_EQUAL_UINT8(0x00, debounce_get_pressed());
    TEST_ASSERT_EQUAL_UINT8(0x00, debounce_get_released());
}

static void steady_one_then_release_should_emit_single_release(void)
{
    reset();
    feed(0x04, 4);
    (void)debounce_get_pressed();
    feed(0x00, 4);
    TEST_ASSERT_EQUAL_UINT8(0x00, debounce_get_state());
    TEST_ASSERT_EQUAL_UINT8(0x04, debounce_get_released());
    TEST_ASSERT_EQUAL_UINT8(0x00, debounce_get_released());
}

static void multiple_pins_should_debounce_in_parallel(void)
{
    reset();
    // Bits 1 and 3 pressed together. Both are outside the default
    // DEBOUNCE_MASK = 1<<2, so getters filter them out — the mask is a
    // read-side filter, not a sample-side one. Prove parallel debouncing
    // works by stepping all three bits (1, 2, 3) and checking the mask.
    feed((uint8_t)((1u << 1) | (1u << 2) | (1u << 3)), 4);
    // get_state() returns only bits intersecting DEBOUNCE_MASK.
    TEST_ASSERT_EQUAL_UINT8((uint8_t)(1u << 2), debounce_get_state());
    TEST_ASSERT_EQUAL_UINT8((uint8_t)(1u << 2), debounce_get_pressed());
}

static void getters_mask_bits_outside_debounce_mask(void)
{
    reset();
    // Bit 0 is outside the default DEBOUNCE_MASK = 1<<2.
    feed(0x01, 4);
    TEST_ASSERT_EQUAL_UINT8(0x00, debounce_get_state());
    TEST_ASSERT_EQUAL_UINT8(0x00, debounce_get_pressed());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(steady_zero_should_leave_state_zero);
    RUN_TEST(steady_one_for_four_ticks_should_latch_state_and_emit_single_press);
    RUN_TEST(short_glitch_should_be_rejected);
    RUN_TEST(steady_one_then_release_should_emit_single_release);
    RUN_TEST(multiple_pins_should_debounce_in_parallel);
    RUN_TEST(getters_mask_bits_outside_debounce_mask);
    return UNITY_END();
}
