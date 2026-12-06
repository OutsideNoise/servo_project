#include <stdint.h>
#include <stdio.h>

#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/pwm.h"
#include "pico/stdio.h"
#include "pico/stdlib.h"

#define SERVO_GPIO 7
#define PWM_PERIOD_US 20000
#define SERVO_LEFT_US 1000
#define SERVO_CENTER_US 1500
#define SERVO_RIGHT_US 2000
#define SERIAL_POLL_TIMEOUT_US 1000

static void set_servo_pulse(uint16_t pulse_width_us)
{
    pwm_set_gpio_level(SERVO_GPIO, pulse_width_us);
}

int main(void)
{
    const uint slice = pwm_gpio_to_slice_num(SERVO_GPIO);
    pwm_config config = pwm_get_default_config();

    gpio_set_function(SERVO_GPIO, GPIO_FUNC_PWM);
    pwm_config_set_clkdiv(&config, (float)clock_get_hz(clk_sys) / 1000000.0f);
    pwm_config_set_wrap(&config, PWM_PERIOD_US - 1);
    pwm_init(slice, &config, true);

    stdio_init_all();
    set_servo_pulse(SERVO_CENTER_US);
    printf("SG90 ready. Send L=left, R=right, C=center.\r\n");

    while (true) {
        const int command = getchar_timeout_us(SERIAL_POLL_TIMEOUT_US);
        if (command < 0) {
            continue;
        }

        switch (command) {
            case 'L':
            case 'l':
                set_servo_pulse(SERVO_LEFT_US);
                printf("Moving left.\r\n");
                break;
            case 'R':
            case 'r':
                set_servo_pulse(SERVO_RIGHT_US);
                printf("Moving right.\r\n");
                break;
            case 'C':
            case 'c':
                set_servo_pulse(SERVO_CENTER_US);
                printf("Moving to center.\r\n");
                break;
            case '\r':
            case '\n':
                break;
            default:
                printf("Unknown command. Send L, R, or C.\r\n");
                break;
        }
    }
}
