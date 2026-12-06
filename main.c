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
#define SERVO_LEFT_US 1000
#define SERVO_CENTER_US 1500
#define SERVO_RIGHT_US 2000
#define SERIAL_POLL_TIMEOUT_US 1000
#define AUTO_MOVE_INTERVAL_US 2000000

static void set_servo_pulse(uint16_t pulse_width_us)
{
    pwm_set_gpio_level(SERVO_GPIO, pulse_width_us);
}

static void print_help(void)
{
    printf("Commands:\r\n"
           "  L/l - move left\r\n"
           "  R/r - move right\r\n"
           "  C/c - move to center\r\n"
           "  A/a - alternate left/right every 2 seconds\r\n"
           "  ?   - print this command list\r\n"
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
    set_servo_pulse(input_high ? SERVO_LEFT_US : SERVO_RIGHT_US);
    bool auto_mode = false;
    bool auto_moving_left = false;
    uint64_t next_auto_move_us = 0;
    printf("SG90 ready. Send ? over USB for command syntax.\r\n");

    while (true) {
        const bool current_input_high = gpio_get(INPUT_GPIO);
        if (current_input_high != input_high) {
            input_high = current_input_high;
            auto_mode = false;
            set_servo_pulse(input_high ? SERVO_LEFT_US : SERVO_RIGHT_US);
            printf("GPIO 6 %s; moving %s.\r\n",
                   input_high ? "high" : "low",
                   input_high ? "left" : "right");
        }

        const int command = getchar_timeout_us(SERIAL_POLL_TIMEOUT_US);
        if (command >= 0) {
            switch (command) {
                case 'L':
                case 'l':
                    auto_mode = false;
                    set_servo_pulse(SERVO_LEFT_US);
                    printf("Moving left.\r\n");
                    break;
                case 'R':
                case 'r':
                    auto_mode = false;
                    set_servo_pulse(SERVO_RIGHT_US);
                    printf("Moving right.\r\n");
                    break;
                case 'C':
                case 'c':
                    auto_mode = false;
                    set_servo_pulse(SERVO_CENTER_US);
                    printf("Moving to center.\r\n");
                    break;
                case 'A':
                case 'a':
                    auto_mode = true;
                    auto_moving_left = true;
                    set_servo_pulse(SERVO_LEFT_US);
                    next_auto_move_us = time_us_64() + AUTO_MOVE_INTERVAL_US;
                    printf("Auto mode started; alternating every 2 seconds. Send L, R, or C to stop.\r\n");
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
            auto_moving_left = !auto_moving_left;
            set_servo_pulse(auto_moving_left ? SERVO_LEFT_US : SERVO_RIGHT_US);
            printf("Auto mode: moving %s.\r\n", auto_moving_left ? "left" : "right");
            next_auto_move_us = now_us + AUTO_MOVE_INTERVAL_US;
        }
    }
}
