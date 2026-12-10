/*
 * Smart Cane - ultrasonic obstacle detection firmware
 * Target : ATmega32A @ 8 MHz (external crystal)
 * Toolchain : Atmel Studio 7 / avr-gcc
 *
 * Principle
 *   1. Timer1 (fast PWM, mode 14) generates the sensor TRIGGER pulse:
 *      10 us high every 65.5 ms on OC1A (PD5).
 *   2. Timer0 (CTC) fires an interrupt every 50 us: this is the time base
 *      used to measure the echo duration.
 *   3. The ECHO line is wired to both INT0 (PD2) and INT1 (PD3):
 *        - INT0, rising edge  -> echo starts -> counter reset
 *        - INT1, falling edge -> echo ends   -> counter copied to PORTA
 *   4. PORTA (PA0..PA7) therefore shows the echo duration in 50 us steps,
 *      i.e. the obstacle distance with ~0.86 cm resolution.
 *
 * Distance = count * 50 us * 343 m/s / 2  ~= count * 0.86 cm
 * 8-bit counter -> full scale 255 * 0.86 cm ~= 2.19 m
 *
 * The register values below are those of the version validated on the
 * prototype; only comments and named constants were added.
 */

#include <avr/io.h>
#include <avr/interrupt.h>

/* --- Timing constants (F_CPU = 8 MHz, prescaler /8 -> 1 tick = 1 us) --- */
#define TRIG_PERIOD_TICKS   65535u  /* ICR1 : 65.5 ms measurement cycle      */
#define TRIG_HIGH_TICKS     9u      /* OCR1A: (9 + 1) us = 10 us trigger     */
#define TIMEBASE_TICKS      49u     /* OCR0 : (49 + 1) us = 50 us time base  */

/* Echo duration, in 50 us units. Shared with the ISRs -> volatile. */
volatile unsigned char val = 0;

/* Time base: +1 every 50 us */
ISR(TIMER0_COMP_vect)
{
    val++;
}

/* Echo rising edge: start of the measurement */
ISR(INT0_vect)
{
    val = 0;
}

/* Echo falling edge: end of the measurement, publish the result */
ISR(INT1_vect)
{
    PORTA = val;
}

int main(void)
{
    /* I/O directions */
    DDRD = 0xF0;    /* PD4..PD7 outputs (PD5 = OC1A trigger), PD2/PD3 = INT0/INT1 inputs */
    DDRB = 0xFF;    /* PORTB outputs (PB3 = OC0)                                         */
    DDRA = 0xFF;    /* PORTA outputs: distance display                                   */

    /* Timer1: fast PWM, TOP = ICR1 (mode 14), non-inverting on OC1A, clk/8 */
    TCCR1A = (1 << COM1A1) | (1 << WGM11);
    TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS11) | (1 << ICNC1);
    ICR1   = TRIG_PERIOD_TICKS;
    OCR1A  = TRIG_HIGH_TICKS;

    /* Timer0: CTC, toggle OC0 on compare match, clk/8 -> 50 us period */
    TCCR0 = (1 << WGM01) | (1 << COM00) | (1 << CS01);
    OCR0  = TIMEBASE_TICKS;
    TIMSK = (1 << OCIE0);           /* compare-match interrupt */

    /* External interrupts: INT0 on rising edge, INT1 on falling edge */
    MCUCR = (1 << ISC01) | (1 << ISC00) | (1 << ISC11);
    GICR  = (1 << INT0) | (1 << INT1);

    sei();

    while (1)
    {
        /* Everything is interrupt-driven. */
    }
}
