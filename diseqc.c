/*
 * DiSEqC 1.2 positioner control (horizontal / azimuth only)
 *
 * Sends DiSEqC 1.2 positioner commands as defined in the Eutelsat DiSEqC
 * Bus Functional Specification 4.2 and the Positioner Application Note 1.0.
 * Target: ATtiny2313 / ATtiny4313 with a 4 MHz crystal.
 *
 * Pins:
 *   PB0  button East       (to GND, internal pull-up)
 *   PB1  button Stop       (hold for 3 s: additionally disable the soft limits)
 *   PB2  button West
 *   PB3  button Reference  (Goto position 0)
 *   PD6  DiSEqC output     (22 kHz tone bursts)
 *
 * DiSEqC bit timing:
 *   bit 0: 1.0 ms tone, 0.5 ms silence
 *   bit 1: 0.5 ms tone, 1.0 ms silence
 * Every byte is sent MSB first and followed by an odd parity bit.
 */

#ifndef F_CPU
#define F_CPU 4000000UL
#endif

#include <avr/io.h>
#include <stdint.h>
#include <util/delay.h>

#define OUT_PORT  PORTD
#define OUT_DDR   DDRD
#define OUT_BIT   PD6

#define BTN_PIN   PINB
#define BTN_PORT  PORTB
#define BTN_EAST  PB0
#define BTN_STOP  PB1
#define BTN_WEST  PB2
#define BTN_REF   PB3
#define BTN_COUNT 4

#define DEBOUNCE_MS 25
#define LIMITS_OFF_HOLD_MS 3000

#define FRAMING_BYTE   0xE0
#define ADDR_AZIMUTH   0x31
#define CMD_HALT       0x60
#define CMD_LIMITS_OFF 0x63
#define CMD_DRIVE_EAST 0x68
#define CMD_DRIVE_WEST 0x69
#define CMD_GOTO       0x6B

/*
 * Timer0 in CTC mode without prescaler is used as time base for the tone.
 * Compare match every 91 cycles -> toggle every 22.75 us -> 21.98 kHz.
 */
#define TONE_OCR ((uint8_t)((F_CPU + 22000UL) / (2UL * 22000UL)) - 1)

static void tone_init(void)
{
    TCCR0A = (1 << WGM01);   /* CTC, OC0A/OC0B disconnected */
    OCR0A = TONE_OCR;
    TCCR0B = (1 << CS00);    /* no prescaler */
}

/* Outputs the 22 kHz tone for the given number of periods, ends with output low */
static void tone(uint8_t periods)
{
    uint8_t toggles = periods * 2;

    TCNT0 = 0;
    TIFR = (1 << OCF0A);
    while (toggles--) {
        while (!(TIFR & (1 << OCF0A)))
            ;
        TIFR = (1 << OCF0A);
        OUT_PORT ^= (1 << OUT_BIT);
    }
    OUT_PORT &= ~(1 << OUT_BIT);
}

static void send_zero(void)
{
    tone(22);            /* 1.0 ms */
    _delay_us(500);
}

static void send_one(void)
{
    tone(11);            /* 0.5 ms */
    _delay_us(1000);
}

/* Sends one byte MSB first, followed by an odd parity bit */
static void send_byte(uint8_t b)
{
    uint8_t parity = 1;

    for (uint8_t i = 0; i < 8; i++) {
        if (b & 0x80) {
            send_one();
            parity ^= 1;
        } else {
            send_zero();
        }
        b <<= 1;
    }

    if (parity)
        send_one();
    else
        send_zero();
}

/* Sends a complete DiSEqC frame: E0, address, command [, data] */
static void send_command(uint8_t cmd, uint8_t data, uint8_t has_data)
{
    OUT_PORT &= ~(1 << OUT_BIT);
    _delay_ms(15);       /* DiSEqC requires at least 15 ms silence before a message */

    send_byte(FRAMING_BYTE);
    send_byte(ADDR_AZIMUTH);
    send_byte(cmd);
    if (has_data)
        send_byte(data);

    OUT_PORT &= ~(1 << OUT_BIT);
}

static void drive_east(void) { send_command(CMD_DRIVE_EAST, 0x00, 1); }
static void drive_west(void) { send_command(CMD_DRIVE_WEST, 0x00, 1); }
static void halt(void)       { send_command(CMD_HALT, 0x00, 0); }
static void reference(void)  { send_command(CMD_GOTO, 0x00, 1); }
static void limits_off(void) { send_command(CMD_LIMITS_OFF, 0x00, 0); }

#define STOP_INDEX 1

static const struct {
    uint8_t bit;
    void (*action)(void);
} buttons[BTN_COUNT] = {
    { BTN_EAST, drive_east },
    { BTN_STOP, halt },        /* STOP_INDEX */
    { BTN_WEST, drive_west },
    { BTN_REF,  reference },
};

static uint8_t is_pressed(uint8_t bit)
{
    return !(BTN_PIN & (1 << bit));
}

int main(void)
{
    /* Fire once per press, re-arm after release */
    uint8_t armed[BTN_COUNT] = { 1, 1, 1, 1 };
    uint16_t stop_held_ms = 0;

    OUT_DDR |= (1 << OUT_BIT);
    OUT_PORT &= ~(1 << OUT_BIT);

    BTN_PORT |= (1 << BTN_EAST) | (1 << BTN_STOP) | (1 << BTN_WEST) | (1 << BTN_REF);

    tone_init();
    _delay_ms(1000);

    for (;;) {
        for (uint8_t n = 0; n < BTN_COUNT; n++) {
            if (!is_pressed(buttons[n].bit)) {
                armed[n] = 1;
            } else if (armed[n]) {
                _delay_ms(DEBOUNCE_MS);
                if (is_pressed(buttons[n].bit)) {
                    armed[n] = 0;
                    buttons[n].action();
                }
            }
        }

        /* Holding Stop sends Limits Off once, e.g. when the motor stops at a stored limit */
        if (is_pressed(BTN_STOP) && !armed[STOP_INDEX]) {
            if (stop_held_ms < LIMITS_OFF_HOLD_MS && ++stop_held_ms == LIMITS_OFF_HOLD_MS)
                limits_off();
        } else {
            stop_held_ms = 0;
        }
        _delay_ms(1);
    }
}
