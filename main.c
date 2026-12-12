#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/pwm.h"
#include "pico/stdio.h"
#include "pico/stdlib.h"

#define SERVO_GPIO 7
#define INPUT_GPIO 6
#define PWM_PERIOD_US 20000
#define SERVO_MIN_PULSE_US 500
#define SERVO_CENTER_US 1500
#define SERVO_MAX_PULSE_US 2500
#define SERVO_RANGE_MIN_US 100
#define SERVO_RANGE_INITIAL_US 300
#define SERVO_RANGE_STEP_US 50
#define SERIAL_POLL_TIMEOUT_US 1000
#define AUTO_MOVE_INTERVAL_US 2000000

typedef enum {
    SERVO_POSITION_LEFT,
    SERVO_POSITION_CENTER,
    SERVO_POSITION_RIGHT
} servo_position_t;

static void set_servo_pulse(uint16_t pulse_width_us)
{
    pwm_set_gpio_level(SERVO_GPIO, pulse_width_us);
}

static void set_servo_position(servo_position_t position, uint16_t range_us)
{
    uint16_t pulse_width_us = SERVO_CENTER_US;

    if (position == SERVO_POSITION_LEFT) {
        pulse_width_us = SERVO_CENTER_US - range_us;
    } else if (position == SERVO_POSITION_RIGHT) {
        pulse_width_us = SERVO_CENTER_US + range_us;
    }

    set_servo_pulse(pulse_width_us);
}

static void print_movement(const char *source, const char *direction, uint16_t range_us)
{
    printf("%s: moving %s; range %u-%u us.\r\n",
           source,
           direction,
           (unsigned)(SERVO_CENTER_US - range_us),
           (unsigned)(SERVO_CENTER_US + range_us));
}

static void print_help(void)
{
    printf("Commands:\r\n"
           "  L/l - move left\r\n"
           "  R/r - move right\r\n"
           "  C/c - move to center\r\n"
           "  A/a - alternate left/right every 2 seconds\r\n"
           "  S/s - stop auto mode and hold current position\r\n"
           "  +   - increase range by 50 us per side\r\n"
           "  -   - decrease range by 50 us per side\r\n"
           "  ?   - print this command list\r\n"
           "Auto mode starts automatically at power-up.\r\n"
           "Range limits: 500-2500 us; default 1200-1800 us.\r\n"
           "GPIO 6 high=left, low=right; a level change stops auto mode.\r\n");
}

int main(void)
{
    const uint slice = pwm_gpio_to_slice_num(SERVO_GPIO);
    pwm_config config = pwm_get_default_config();

    gpio_init(INPUT_GPIO);
    gpio_set_dir(INPUT_GPIO, GPIO_IN);
    gpio_pull_down(INPUT_GPIO);

    gpio_set_function(SERVO_GPIO, GPIO_FUNC_PWM);
    pwm_config_set_clkdiv(&config, (float)clock_get_hz(clk_sys) / 1000000.0f);
    pwm_config_set_wrap(&config, PWM_PERIOD_US - 1);
    pwm_init(slice, &config, true);

    stdio_init_all();
    bool input_high = gpio_get(INPUT_GPIO);
    uint16_t servo_range_us = SERVO_RANGE_INITIAL_US;
    servo_position_t servo_position =
        input_high ? SERVO_POSITION_LEFT : SERVO_POSITION_RIGHT;
    set_servo_position(servo_position, servo_range_us);
    bool auto_mode = true;
    uint64_t next_auto_move_us = time_us_64() + AUTO_MOVE_INTERVAL_US;
    printf("SG90 ready. Auto mode started; send S to stop or ? for commands.\r\n");

    while (true) {
        const bool current_input_high = gpio_get(INPUT_GPIO);
        if (current_input_high != input_high) {
            input_high = current_input_high;
            auto_mode = false;
            servo_position = input_high ? SERVO_POSITION_LEFT : SERVO_POSITION_RIGHT;
            set_servo_position(servo_position, servo_range_us);
            print_movement(input_high ? "GPIO 6 high" : "GPIO 6 low",
                           input_high ? "left" : "right",
                           servo_range_us);
        }

        const int command = getchar_timeout_us(SERIAL_POLL_TIMEOUT_US);
        if (command >= 0) {
            switch (command) {
                case 'L':
                case 'l':
                    auto_mode = false;
                    servo_position = SERVO_POSITION_LEFT;
                    set_servo_position(servo_position, servo_range_us);
                    print_movement("USB command", "left", servo_range_us);
                    break;
                case 'R':
                case 'r':
                    auto_mode = false;
                    servo_position = SERVO_POSITION_RIGHT;
                    set_servo_position(servo_position, servo_range_us);
                    print_movement("USB command", "right", servo_range_us);
                    break;
                case 'C':
                case 'c':
                    auto_mode = false;
                    servo_position = SERVO_POSITION_CENTER;
                    set_servo_position(servo_position, servo_range_us);
                    print_movement("USB command", "to center", servo_range_us);
                    break;
                case 'S':
                case 's':
                    auto_mode = false;
                    printf("Auto mode stopped; holding current position.\r\n");
                    break;
                case 'A':
                case 'a':
                    auto_mode = true;
                    servo_position = SERVO_POSITION_LEFT;
                    set_servo_position(servo_position, servo_range_us);
                    next_auto_move_us = time_us_64() + AUTO_MOVE_INTERVAL_US;
                    print_movement("Auto mode started", "left", servo_range_us);
                    printf("Alternating every 2 seconds. Send S to stop.\r\n");
                    break;
                case '+':
                    if (servo_range_us < SERVO_MAX_PULSE_US - SERVO_CENTER_US) {
                        servo_range_us += SERVO_RANGE_STEP_US;
                        set_servo_position(servo_position, servo_range_us);
                        printf("Range increased: %u-%u us.\r\n",
                               (unsigned)(SERVO_CENTER_US - servo_range_us),
                               (unsigned)(SERVO_CENTER_US + servo_range_us));
                    } else {
                        printf("Range is at its maximum: %u-%u us.\r\n",
                               (unsigned)SERVO_MIN_PULSE_US,
                               (unsigned)SERVO_MAX_PULSE_US);
                    }
                    break;
                case '-':
                    if (servo_range_us > SERVO_RANGE_MIN_US) {
                        servo_range_us -= SERVO_RANGE_STEP_US;
                        set_servo_position(servo_position, servo_range_us);
                        printf("Range decreased: %u-%u us.\r\n",
                               (unsigned)(SERVO_CENTER_US - servo_range_us),
                               (unsigned)(SERVO_CENTER_US + servo_range_us));
                    } else {
                        printf("Range is at its minimum: %u-%u us.\r\n",
                               (unsigned)(SERVO_CENTER_US - SERVO_RANGE_MIN_US),
                               (unsigned)(SERVO_CENTER_US + SERVO_RANGE_MIN_US));
                    }
                    break;
                case '?':
                    print_help();
                    break;
                case '\r':
                case '\n':
                    break;
                default:
                    printf("Unknown command. Send ? for command syntax.\r\n");
                    break;
            }
        }

        const uint64_t now_us = time_us_64();
        if (auto_mode && now_us >= next_auto_move_us) {
            servo_position = servo_position == SERVO_POSITION_LEFT
                ? SERVO_POSITION_RIGHT
                : SERVO_POSITION_LEFT;
            set_servo_position(servo_position, servo_range_us);
            print_movement("Auto mode",
                           servo_position == SERVO_POSITION_LEFT ? "left" : "right",
                           servo_range_us);
            next_auto_move_us = now_us + AUTO_MOVE_INTERVAL_US;
        }
    }
}
