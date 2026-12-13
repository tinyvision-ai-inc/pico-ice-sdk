/*
 * MIT License
 *
 * Copyright (c) 2025-2026 tinyVision.ai
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

// pico-sdk
#include "hardware/clocks.h"
#include "pico/stdlib.h"

// pico-ice-sdk
#include "ice_HAL.h"
#include "ice_fpga.h"

int ice_fpga_init(const ice_fpga fpga, uint32_t freq_hz)
{
    uint32_t xosc_freq = AS_KHZ(frequency_count_khz(CLOCKS_FC0_SRC_VALUE_XOSC_CLKSRC));
    uint32_t sys_pll_freq = AS_KHZ(frequency_count_khz(CLOCKS_FC0_SRC_VALUE_PLL_SYS_CLKSRC_PRIMARY));
    uint32_t usb_pll_freq = AS_KHZ(frequency_count_khz(CLOCKS_FC0_SRC_VALUE_PLL_USB_CLKSRC_PRIMARY));
    uint src = CLOCKS_CLK_GPOUT0_CTRL_AUXSRC_VALUE_CLKSRC_PLL_USB;
    float div = (float)usb_pll_freq / (float)freq_hz;

    if (freq_hz > usb_pll_freq) {
        src = CLOCKS_CLK_GPOUT0_CTRL_AUXSRC_VALUE_CLKSRC_PLL_SYS;
        div = (float)sys_pll_freq / (float)freq_hz;
    } else if (freq_hz <= xosc_freq) {
        src = CLOCKS_CLK_GPOUT0_CTRL_AUXSRC_VALUE_XOSC_CLKSRC;
        div = (float)xosc_freq / (float)freq_hz;
    }

    clock_gpio_init(fpga.pin_clock, src, div);
    ice_hal_gpio_init(fpga.pin_creset);

    return 0;
}

int ice_fpga_stop(const ice_fpga fpga)
{
    ice_hal_gpio_init(fpga.pin_creset);
    ice_hal_gpio_set_0(fpga.pin_creset);

    return 0;
}

// Datasheet iCE40 Programming Configuration - 3.1. Mode Selection
int ice_fpga_start(const ice_fpga fpga)
{
    // To take the FPGA out of reset
    ice_hal_gpio_init(fpga.pin_creset);
    ice_hal_gpio_set_1(fpga.pin_creset);

    return ice_fpga_configured(fpga);
}

int ice_fpga_configured(const ice_fpga fpga)
{
    // For sensing configuration status.
    ice_hal_gpio_init(fpga.pin_cdone);

    /* Wait that the configuration is finished before interfering.
     * This makes sure the SPI bus is not driven by both the FPGA
     * (reading from flash) and the RP2040 (configuring the flash).
     * Note that if the flash is corrupted, this function will time out!
     */
    for (uint8_t timeout = 100; !ice_hal_gpio_get(fpga.pin_cdone); timeout--) {
        if (timeout == 0) {
            // if the FPGA could not start, it would keep the clock active,
            // which disturpts the rest of the signals, including SWD
            ice_fpga_stop(fpga);
            return -ENODEV;
        }
        sleep_ms(1);
    }
    return 0;
}

int ice_fpga_deinit(const ice_fpga fpga)
{
    return 0;
}
