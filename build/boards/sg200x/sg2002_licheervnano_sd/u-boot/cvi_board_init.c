__attribute__((optimize("O0")))
// 1.26ms
void suck_loop(uint64_t loop) {
        loop = loop * 50 * 100;
        uint64_t a;
        while (loop > 0) {
                a = loop / (uint64_t)99;
                a = loop / (uint64_t)77;
                a = loop / (uint64_t)55;
                a = loop / (uint64_t)33;
                a = loop / (uint64_t)11;
                a = loop / (uint64_t)999;
                a = loop / (uint64_t)777;
                a = loop / (uint64_t)555;
                a = loop / (uint64_t)333;
                a = loop / (uint64_t)111;
                a = loop / (uint64_t)9999;
                a = loop / (uint64_t)7777;
                a = loop / (uint64_t)5555;
                a = loop / (uint64_t)3333;
                a = loop / (uint64_t)1111;
                a = loop / (uint64_t)99999;
                a = loop / (uint64_t)77777;
                a = loop / (uint64_t)55555;
                a = loop / (uint64_t)33333;
                a = loop / (uint64_t)11111;
                loop--;
        }
}

static inline void user_led_on(void) {
	uint32_t val;

        val = mmio_read_32(0x03020000);
        val |= (1 << 14);
        mmio_write_32(0x03020000, val);
}

static inline void user_led_off(void) {
	uint32_t val;

        val = mmio_read_32(0x03020000);
        val &= ~(1 << 14);
        mmio_write_32(0x03020000, val);
}

static inline void user_led_toggle(void) {
	uint32_t val;

        val = mmio_read_32(0x03020000);
        val ^= (1 << 14);
        mmio_write_32(0x03020000, val);
}

int cvi_board_init(void)
{
        uint32_t val;

	// user led
	mmio_write_32(0x03001038, 0x3); // GPIOA 14 GPIO_MODE
	val = mmio_read_32(0x03020004); // GPIOA DIR
        val |= (1 << 14); // output
        mmio_write_32(0x03020004, val);
	user_led_toggle();

        // wifi power reset
        mmio_write_32(0x0300104C, 0x3); // GPIOA 26
        val = mmio_read_32(0x03020004); // GPIOA DIR
        val |= (1 << 26); // output
        mmio_write_32(0x03020004, val);

        val = mmio_read_32(0x03020000); // signal level
        val &= ~(1 << 26); // set level to low
        mmio_write_32(0x03020000, val);

        suck_loop(50);
	user_led_toggle();

        val = mmio_read_32(0x03020000); // signal level
        val |= (1 << 26); // set level to high
        mmio_write_32(0x03020000, val);

        // wifi sdio pinmux / RTC I2C3, Power & GND
        mmio_write_32(0x030010D0, 0x0); // D3
        mmio_write_32(0x030010D4, 0x3); // D2 -> PWR_GPIO_19 (GPIO P19 - RTC GND)
        mmio_write_32(0x030010D8, 0x3); // D1 -> PWR_GPIO_20 (GPIO P20 - RTC Power)
        mmio_write_32(0x030010DC, 0x0); // D0
        mmio_write_32(0x030010E0, 0x2); // CMD -> IIC3_SCL (GPIO P22)
        mmio_write_32(0x030010E4, 0x2); // CLK -> IIC3_SDA (GPIO P23)
        mmio_write_32(0x050270b0, 0x0); // Reset SD1_CLK selphy (disable PHY LED override)
        mmio_write_32(0x050270b4, 0x0); // Reset SD1_CMD selphy (disable PHY LED override)

        // GPIO P19: RTC GND (PORTE / PWR_GPIO_19)
        val = mmio_read_32(0x05021004); // PORTE DIR
        val |= (1 << 19); // output
        mmio_write_32(0x05021004, val);
        val = mmio_read_32(0x05021000); // PORTE DATA
        val &= ~(1 << 19); // output LOW (GND)
        mmio_write_32(0x05021000, val);

        // GPIO P20: RTC Power (PORTE / PWR_GPIO_20)
        val = mmio_read_32(0x05021004); // PORTE DIR
        val |= (1 << 20); // output
        mmio_write_32(0x05021004, val);
        val = mmio_read_32(0x05021000); // PORTE DATA
        val |= (1 << 20); // power ON
        mmio_write_32(0x05021000, val);

        // spi2 pinmux
        // mmio_write_32(0x030010D0, 0x1); // CS
        // mmio_write_32(0x030010DC, 0x1); // MISO
        // mmio_write_32(0x030010E0, 0x1); // MOSI
        // mmio_write_32(0x030010E4, 0x1); // SCK
        // mmio_write_32(0x030010D8, 0x3); // DC
        // mmio_write_32(0x03001038, 0x3); // RESET

        // uart bluetooth
        mmio_write_32(0x03001070, 0x1); // GPIOA 28 UART1 TX
        mmio_write_32(0x03001074, 0x1); // GPIOA 29 UART1 RX
        mmio_write_32(0x03001068, 0x4); // GPIOA 18 UART1 CTS
        mmio_write_32(0x03001064, 0x4); // GPIOA 19 UART1 RTS

        // PWM
        //mmio_write_32(0x03001068, 0x2); // GPIOA 18 PWM 6

        // lcd reset
        mmio_write_32(0x030010A4, 0x0); // PWRGPIO 0 GPIO_MODE

	user_led_toggle();
        // lcd backlight
        //mmio_write_32(0x030010EC, 0x0); // GPIOB 0 PWM0_BUCK
	// for licheervnano alpha
	val = mmio_read_32(0x03021000); // signal level
        val |= (1 << 0); // set level to high
        mmio_write_32(0x03021000, val);
        val = mmio_read_32(0x03021004); // GPIOB DIR
        val |= (1 << 0); // output
        mmio_write_32(0x03021004, val);
        mmio_write_32(0x030010EC, 0x3); // GPIOB 0 GPIO_MODE

	// for licheervnano beta
	//mmio_write_32(0x030010ac, 0x4); // PWRGPIO 2 PWM 10
	mmio_write_32(0x030010ac, 0x0); // PWRGPIO 2 GPIO_MODE

        // camera function
        //mmio_write_32(0x0300116C, 0x5); // RX4N CAM_MCLK0 for alpha
        mmio_write_32(0x0300118C, 0x5); // RX0N CAM_MCLK1 for beta

	// spi1 on mipi csi 
	/*
	mmio_write_32(0x0300116C, 0x7); // spi1 clk   GPIOC2 MIPI_RX4N
	mmio_write_32(0x03001170, 0x7); // spi1 cs    GPIOC3 MIPI_RX4P
	mmio_write_32(0x03001174, 0x7); // spi1 miso  GPIOC4 MIPI_RX3N
	mmio_write_32(0x03001178, 0x7); // spi1 mosi  GPIOC5 MIPI_RX3P
	*/
	

        // camera/tp i2c
        mmio_write_32(0x03001090, 0x5); // PWR_GPIO6 IIC4_SCL
        mmio_write_32(0x03001098, 0x5); // PWR_GPIO8 IIC4_SDA

        // tp function
        mmio_write_32(0x03001084, 0x3); // PWR_SEQ1 PWR_GPIO[3]
        mmio_write_32(0x03001088, 0x3); // PWR_SEQ2 PWR_GPIO[4]
        mmio_write_32(0x05027078, 0x11);// Unlock PWR_GPIO[3]
        mmio_write_32(0x0502707c, 0x11);// Unlock PWR_GPIO[4]

	// RV-3032 RTC: Soft I2C (Pin 1 SCL: GPIOA 17, Pin 2 SDA: GPIOA 16)
	mmio_write_32(0x03001040, 0x3); // UART0_TX pad -> XGPIOA_16 (SDA)
	mmio_write_32(0x03001044, 0x3); // UART0_RX pad -> XGPIOA_17 (SCL)

	// RV-3032 RTC Power: Pin 4 (GPIOA 15 - output HIGH / 3.3V VDD)
	mmio_write_32(0x0300103C, 0x3); // SPK_EN pad -> XGPIOA_15
	val = mmio_read_32(0x03020004); // GPIOA DIR
	val |= (1 << 15); // output
	mmio_write_32(0x03020004, val);
	val = mmio_read_32(0x03020000); // GPIOA DATA
	val |= (1 << 15); // output HIGH (VDD for RV-3032)
	mmio_write_32(0x03020000, val);

	// bitbang spi
	mmio_write_32(0x03001060, 0x03); // GPIOA 24 GPIO_MODE
	mmio_write_32(0x0300105C, 0x03); // GPIOA 23 GPIO_MODE
	mmio_write_32(0x03001054, 0x03); // GPIOA 25 GPIO_MODE
	mmio_write_32(0x03001050, 0x03); // GPIOA 22 GPIO_MODE

        // wait hardware bootup
        suck_loop(50);
	user_led_off();
        return 0;
}
