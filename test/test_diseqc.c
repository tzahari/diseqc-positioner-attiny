/*
 * Emulator test for diseqc.elf using simavr.
 *
 * The firmware runs on a simulated ATtiny2313 / ATtiny4313. The test presses
 * buttons on PB0..PB3, records every level change on PD6 with its CPU cycle,
 * decodes the 22 kHz tone bursts back into DiSEqC bytes and checks bytes,
 * parity, tone frequency, bit timing, the pause before a message and the
 * button debouncing.
 *
 * Usage: test_diseqc <firmware.elf> [mcu]
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "sim_avr.h"
#include "sim_elf.h"
#include "avr_ioport.h"

#define F_CPU        4000000UL
#define CYCLES_PER_MS (F_CPU / 1000UL)

#define BTN_EAST 0
#define BTN_STOP 1
#define BTN_WEST 2
#define BTN_REF  3

#define MAX_EDGES  200000
#define MAX_BURSTS 1000
#define MAX_FRAMES 16
#define MAX_BYTES  8

/* Timing limits */
#define TONE_FREQ_MIN    (22000.0 * 0.8)
#define TONE_FREQ_MAX    (22000.0 * 1.2)
#define TONE_TOLERANCE   0.10           /* +-10 % on 0.5 ms / 1.0 ms tone length */
#define BIT_TOLERANCE    0.10           /* +-10 % on 1.5 ms bit period */
#define BURST_GAP_CYCLES 1000           /* > 250 us without edge ends a burst */
#define FRAME_GAP_CYCLES (10 * CYCLES_PER_MS)
#define MIN_PAUSE_MS     15.0
#define DEBOUNCE_MS      25.0

typedef struct {
    avr_cycle_count_t cycle;
    uint8_t value;
} edge_t;

typedef struct {
    avr_cycle_count_t start;
    avr_cycle_count_t end;
    int toggles;
} burst_t;

typedef struct {
    int nbytes;
    uint8_t bytes[MAX_BYTES];
    avr_cycle_count_t start;
    int valid;
} frame_t;

static avr_t *avr;
static avr_irq_t *button_irq[4];

static edge_t edges[MAX_EDGES];
static int edge_count;
static uint8_t last_level;

static int failures;
static int checks;

#define CHECK(cond, ...)                                  \
    do {                                                  \
        checks++;                                         \
        if (!(cond)) {                                    \
            failures++;                                   \
            printf("    FAIL: ");                         \
            printf(__VA_ARGS__);                          \
            printf("\n");                                 \
        }                                                 \
    } while (0)

static void output_changed(struct avr_irq_t *irq, uint32_t value, void *param)
{
    (void)irq;
    (void)param;

    value = value ? 1 : 0;
    if (value == last_level)
        return;
    last_level = (uint8_t)value;
    if (edge_count < MAX_EDGES) {
        edges[edge_count].cycle = avr->cycle;
        edges[edge_count].value = (uint8_t)value;
        edge_count++;
    }
}

static void run_cycles(avr_cycle_count_t cycles)
{
    avr_cycle_count_t target = avr->cycle + cycles;

    while (avr->cycle < target) {
        int state = avr_run(avr);
        if (state == cpu_Done || state == cpu_Crashed) {
            printf("simulation stopped (state %d)\n", state);
            exit(2);
        }
    }
}

static void run_ms(double ms)
{
    run_cycles((avr_cycle_count_t)(ms * CYCLES_PER_MS));
}

static void set_button(int bit, int pressed)
{
    /* Buttons pull to GND, released state is high */
    avr_raise_irq(button_irq[bit], pressed ? 0 : 1);
}

static void clear_capture(void)
{
    edge_count = 0;
}

/* Groups the captured edges into tone bursts */
static int find_bursts(burst_t *bursts)
{
    int n = 0;

    for (int i = 0; i < edge_count; i++) {
        if (n == 0 || edges[i].cycle - bursts[n - 1].end > BURST_GAP_CYCLES) {
            if (n == MAX_BURSTS)
                break;
            bursts[n].start = edges[i].cycle;
            bursts[n].toggles = 0;
            n++;
        }
        bursts[n - 1].end = edges[i].cycle;
        bursts[n - 1].toggles++;
    }
    return n;
}

/* Decodes the bursts into frames and checks the timing of every bit */
static int decode_frames(frame_t *frames)
{
    static burst_t bursts[MAX_BURSTS];
    int nbursts = find_bursts(bursts);
    int nframes = 0;
    int first = 0;

    while (first < nbursts && nframes < MAX_FRAMES) {
        int last = first;
        while (last + 1 < nbursts && bursts[last + 1].start - bursts[last].end < FRAME_GAP_CYCLES)
            last++;

        frame_t *f = &frames[nframes++];
        memset(f, 0, sizeof(*f));
        f->start = bursts[first].start;
        f->valid = 1;

        int nbits = last - first + 1;
        if (nbits % 9 != 0 || nbits / 9 > MAX_BYTES) {
            CHECK(0, "frame has %d bits, expected a multiple of 9", nbits);
            f->valid = 0;
            first = last + 1;
            continue;
        }

        uint8_t byte = 0;
        int ones = 0;
        for (int b = 0; b < nbits; b++) {
            const burst_t *bu = &bursts[first + b];

            CHECK(bu->toggles % 2 == 0, "burst %d ends high (%d toggles)", b, bu->toggles);
            CHECK(bu->toggles >= 4, "burst %d too short (%d toggles)", b, bu->toggles);
            if (bu->toggles < 4)
                continue;

            double half_period = (double)(bu->end - bu->start) / (bu->toggles - 1);
            double freq = F_CPU / (2.0 * half_period);
            double tone_ms = half_period * bu->toggles / CYCLES_PER_MS;

            CHECK(freq >= TONE_FREQ_MIN && freq <= TONE_FREQ_MAX,
                  "bit %d: tone frequency %.0f Hz out of range", b, freq);

            int bit;
            if (tone_ms > 0.75) {
                bit = 0;
                CHECK(tone_ms >= 1.0 * (1 - TONE_TOLERANCE) && tone_ms <= 1.0 * (1 + TONE_TOLERANCE),
                      "bit %d: tone %.3f ms, expected 1.0 ms", b, tone_ms);
            } else {
                bit = 1;
                CHECK(tone_ms >= 0.5 * (1 - TONE_TOLERANCE) && tone_ms <= 0.5 * (1 + TONE_TOLERANCE),
                      "bit %d: tone %.3f ms, expected 0.5 ms", b, tone_ms);
            }

            if (b + 1 < nbits) {
                double period_ms = (double)(bursts[first + b + 1].start - bu->start) / CYCLES_PER_MS;
                CHECK(period_ms >= 1.5 * (1 - BIT_TOLERANCE) && period_ms <= 1.5 * (1 + BIT_TOLERANCE),
                      "bit %d: bit period %.3f ms, expected 1.5 ms", b, period_ms);
            }

            if (b % 9 < 8) {
                byte = (uint8_t)((byte << 1) | bit);
                ones += bit;
            } else {
                ones += bit;
                CHECK(ones % 2 == 1, "byte %d (0x%02X): parity bit %d is not odd parity",
                      b / 9, byte, bit);
                f->bytes[f->nbytes++] = byte;
                byte = 0;
                ones = 0;
            }
        }
        first = last + 1;
    }
    return nframes;
}

static void print_frame(const frame_t *f)
{
    for (int i = 0; i < f->nbytes; i++)
        printf("%s%02X", i ? " " : "", f->bytes[i]);
}

static void check_frame(const frame_t *f, const uint8_t *expected, int n)
{
    int same = f->valid && f->nbytes == n && memcmp(f->bytes, expected, (size_t)n) == 0;

    printf("    sent: ");
    print_frame(f);
    printf("\n");

    if (!same) {
        CHECK(0, "unexpected frame content");
        printf("    expected: ");
        for (int i = 0; i < n; i++)
            printf("%s%02X", i ? " " : "", expected[i]);
        printf("\n");
    } else {
        CHECK(1, "frame content");
    }
}

static void begin_test(const char *name)
{
    printf("[%s]\n", name);
}

static void end_test(int failures_before)
{
    printf("    %s\n", failures == failures_before ? "ok" : "FAILED");
}

/* Presses a button, holds it, releases it and checks the single resulting frame */
static void test_button(const char *name, int bit, const uint8_t *expected, int n)
{
    static frame_t frames[MAX_FRAMES];
    int before = failures;

    begin_test(name);
    clear_capture();

    avr_cycle_count_t pressed_at = avr->cycle;
    set_button(bit, 1);
    run_ms(150);
    set_button(bit, 0);
    run_ms(100);

    int nframes = decode_frames(frames);
    CHECK(nframes == 1, "expected 1 frame, got %d", nframes);
    if (nframes >= 1) {
        check_frame(&frames[0], expected, n);

        double delay_ms = (double)(frames[0].start - pressed_at) / CYCLES_PER_MS;
        CHECK(delay_ms >= (DEBOUNCE_MS + MIN_PAUSE_MS) * 0.98,
              "frame starts %.2f ms after press, expected >= %.0f ms (debounce + pause)",
              delay_ms, DEBOUNCE_MS + MIN_PAUSE_MS);
    }
    CHECK(last_level == 0, "output not low after frame");
    end_test(before);
}

static void test_idle(void)
{
    int before = failures;

    begin_test("idle: no output without button press");
    clear_capture();
    run_ms(500);
    CHECK(edge_count == 0, "%d edges on output while idle", edge_count);
    CHECK(last_level == 0, "output not low while idle");
    end_test(before);
}

static void test_hold(void)
{
    static frame_t frames[MAX_FRAMES];
    int before = failures;

    begin_test("hold East for 1 s: exactly one frame");
    clear_capture();
    set_button(BTN_EAST, 1);
    run_ms(1000);
    set_button(BTN_EAST, 0);
    run_ms(100);
    int nframes = decode_frames(frames);
    CHECK(nframes == 1, "expected 1 frame, got %d", nframes);
    end_test(before);
}

static void test_glitch(void)
{
    static frame_t frames[MAX_FRAMES];
    int before = failures;

    begin_test("10 ms glitch on West: no frame");
    clear_capture();
    set_button(BTN_WEST, 1);
    run_ms(10);
    set_button(BTN_WEST, 0);
    run_ms(200);
    int nframes = decode_frames(frames);
    CHECK(nframes == 0, "expected no frame, got %d", nframes);
    end_test(before);
}

static void test_bouncing_press(void)
{
    static frame_t frames[MAX_FRAMES];
    static const uint8_t expected[] = { 0xE0, 0x31, 0x60 };
    int before = failures;

    begin_test("bouncing press on Stop: exactly one frame");
    clear_capture();
    for (int i = 0; i < 5; i++) {
        set_button(BTN_STOP, 1);
        run_ms(1);
        set_button(BTN_STOP, 0);
        run_ms(1);
    }
    set_button(BTN_STOP, 1);
    run_ms(200);
    /* Bouncing release */
    for (int i = 0; i < 5; i++) {
        set_button(BTN_STOP, 0);
        run_ms(1);
        set_button(BTN_STOP, 1);
        run_ms(1);
    }
    set_button(BTN_STOP, 0);
    run_ms(200);
    int nframes = decode_frames(frames);
    CHECK(nframes == 1, "expected 1 frame, got %d", nframes);
    if (nframes >= 1)
        check_frame(&frames[0], expected, 3);
    end_test(before);
}

static void test_repeat(void)
{
    static frame_t frames[MAX_FRAMES];
    int before = failures;

    begin_test("press East, release, press East again: two frames");
    clear_capture();
    for (int i = 0; i < 2; i++) {
        set_button(BTN_EAST, 1);
        run_ms(150);
        set_button(BTN_EAST, 0);
        run_ms(100);
    }
    int nframes = decode_frames(frames);
    CHECK(nframes == 2, "expected 2 frames, got %d", nframes);
    end_test(before);
}

/* Holds Stop for the given time and checks Halt, optionally followed by Limits Off */
static void test_stop_hold(const char *name, double hold_ms, int expect_limits_off)
{
    static frame_t frames[MAX_FRAMES];
    static const uint8_t halt[] = { 0xE0, 0x31, 0x60 };
    static const uint8_t limits_off[] = { 0xE0, 0x31, 0x63 };
    int before = failures;

    begin_test(name);
    clear_capture();
    avr_cycle_count_t pressed_at = avr->cycle;
    set_button(BTN_STOP, 1);
    run_ms(hold_ms);
    set_button(BTN_STOP, 0);
    run_ms(200);

    int nframes = decode_frames(frames);
    int expected_frames = expect_limits_off ? 2 : 1;
    CHECK(nframes == expected_frames, "expected %d frames, got %d", expected_frames, nframes);
    if (nframes >= 1)
        check_frame(&frames[0], halt, 3);
    if (expect_limits_off && nframes >= 2) {
        check_frame(&frames[1], limits_off, 3);
        double delay_ms = (double)(frames[1].start - pressed_at) / CYCLES_PER_MS;
        CHECK(delay_ms >= 3000.0, "Limits Off starts %.0f ms after press, expected >= 3000 ms", delay_ms);
    }
    end_test(before);
}

int main(int argc, char **argv)
{
    const char *elf_path = argc > 1 ? argv[1] : "diseqc.elf";
    const char *mcu = argc > 2 ? argv[2] : "attiny2313";
    elf_firmware_t fw;

    memset(&fw, 0, sizeof(fw));
    if (elf_read_firmware(elf_path, &fw) != 0) {
        printf("cannot read firmware %s\n", elf_path);
        return 2;
    }

    avr = avr_make_mcu_by_name(mcu);
    if (!avr) {
        printf("unknown mcu %s\n", mcu);
        return 2;
    }
    avr_init(avr);
    avr->log = LOG_ERROR;
    fw.frequency = F_CPU;
    avr_load_firmware(avr, &fw);

    for (int i = 0; i < 4; i++) {
        button_irq[i] = avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('B'), i);
        set_button(i, 0);
    }
    avr_irq_register_notify(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('D'), 6),
                            output_changed, NULL);

    printf("Firmware: %s on %s @ %lu Hz\n\n", elf_path, mcu, (unsigned long)F_CPU);

    /* Startup delay of the firmware */
    clear_capture();
    run_ms(1100);

    test_idle();

    static const uint8_t east[] = { 0xE0, 0x31, 0x68, 0x00 };
    static const uint8_t stop[] = { 0xE0, 0x31, 0x60 };
    static const uint8_t west[] = { 0xE0, 0x31, 0x69, 0x00 };
    static const uint8_t ref[]  = { 0xE0, 0x31, 0x6B, 0x00 };

    test_button("East  (PB0): Drive East", BTN_EAST, east, 4);
    test_button("Stop  (PB1): Halt", BTN_STOP, stop, 3);
    test_button("West  (PB2): Drive West", BTN_WEST, west, 4);
    test_button("Ref   (PB3): Goto 0", BTN_REF, ref, 4);

    test_hold();
    test_glitch();
    test_bouncing_press();
    test_repeat();
    test_stop_hold("hold Stop for 2 s: only Halt", 2000, 0);
    test_stop_hold("hold Stop for 5 s: Halt, then Limits Off once", 5000, 1);
    test_stop_hold("hold Stop for 5 s again: Limits Off again", 5000, 1);

    printf("\n%d checks, %d failed\n", checks, failures);
    printf("%s\n", failures ? "TEST FAILED" : "ALL TESTS PASSED");
    return failures ? 1 : 0;
}
