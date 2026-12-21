# LicheeRV Nano Build - MEL110 Clocksetter

Customized Buildroot & Linux SDK for the **Sipeed LicheeRV Nano** (Sophgo SG2002 RISC-V SoC), configured as a production image for programming and testing **NXP PCF2129AT** and **Micro Crystal RV-3032-C7** Real-Time Clock (RTC) modules.

---

## Hardware Pinout & Wiring

The image configures dedicated pins for both RTC modules on separate I2C buses (since both RTCs share the same 7-bit I2C address `0x51`):

### NXP PCF2129AT RTC (Hardware I2C3, `/dev/rtc0`)

| Pin Name | Pad Register | Mode / Function | Role | Notes |
|---|---|---|---|---|
| **GPIO P22** | `0x030010E0` (`SD1_CMD`) | Function 2 (`IIC3_SCL`) | **I2C3 SCL** | Hardware I2C Clock |
| **GPIO P23** | `0x030010E4` (`SD1_CLK`) | Function 2 (`IIC3_SDA`) | **I2C3 SDA** | Hardware I2C Data |
| **GPIO P20** | `0x030010D8` (`SD1_D1`)  | Function 3 (`PWR_GPIO_20`) | **RTC VDD Power** | Switched 3.3V power pin (controlled via `pcf2129-tool` / devmem) |
| **GPIO P19** | `0x030010D4` (`SD1_D2`)  | Function 3 (`PWR_GPIO_19`) | **RTC GND** | Fixed output LOW (hardware ground reference) |
| **GPIO A14** | `0x03001038` (`SD0_PWR_EN`) | Function 3 (`XGPIOA_14`) | **User Activity LED** | Default system activity LED |

### Micro Crystal RV-3032-C7 RTC (Soft I2C `i2c-5`, `/dev/rtc1`)

Pins 1 through 4 form a continuous 1x4 physical block on the header with SCL, SDA, GND, and VDD directly adjacent:

| Header Pin | Pin Name | Pad Register | Mode / Function | Role | Notes |
|---|---|---|---|---|---|
| **Pin 1 (J1)** | **GPIO A17** | `0x03001044` (`UART0_RX`) | Function 3 (`XGPIOA_17`) | **Soft I2C SCL** | I2C Clock (bus 5, 100 kHz bitbang) |
| **Pin 2 (J2)** | **GPIO A16** | `0x03001040` (`UART0_TX`) | Function 3 (`XGPIOA_16`) | **Soft I2C SDA** | I2C Data (bus 5, 100 kHz bitbang) |
| **Pin 3 (J3)** | **GND** | System Ground | Hardware GND | **RTC GND** | Direct hardware ground reference |
| **Pin 4 (J4)** | **GPIO A15** | `0x0300103C` (`SPK_EN`)   | Function 3 (`XGPIOA_15`) | **RTC VDD Power** | Switched 3.3V power pin (controlled via `rv3032-tool` / devmem) |

---

## Production RTC Tool (`pcf2129-tool`)

The image includes `/usr/local/bin/pcf2129-tool`, a production utility for detecting, writing, power-cycling, and verifying PCF2129AT RTC chips.

### Common Commands

- **Write & Verify RTC Clock (Production Workflow):**
  ```sh
  # Write current system time (e.g. from NTP or local clock):
  pcf2129-tool write

  # Write an explicit UTC timestamp:
  pcf2129-tool write "2026-12-15 20:30:00"
  ```
  **What `write` does automatically:**
  1. Enforces GPIO P19 as output LOW (GND) via `libgpiod` (`gpioset`).
  2. Powers ON GPIO P20 (RTC VDD) via `libgpiod` (`gpioset`).
  3. Verifies device presence via `i2c-tools` (`i2cget`).
  4. Programs the RTC via `/dev/rtc0` (`hwclock -w`) and direct BCD registers via `i2cset`.
  5. Reads back the initial timestamp via `hwclock -r` and `i2cget`.
  6. Toggles GPIO P20 power **OFF** for 250 ms (exceeding the 200 ms minimum requirement) to test battery backup / power loss.
  7. Powers GPIO P20 back **ON** and re-reads the time to ensure timekeeping was retained.

- **Read RTC Time:**
  ```sh
  pcf2129-tool read
  ```
  Reads both via `hwclock -r` and direct BCD registers using `i2ctransfer`.

- **Detect RTC on I2C3:**
  ```sh
  pcf2129-tool detect
  ```
  Scans I2C bus 3 using `i2cdetect -y -r 3` and queries register 0x00 via `i2cget`.

- **Inspect Hardware & Pin Status:**
  ```sh
  pcf2129-tool status
  ```
  Displays `libgpiod` chip detection (`gpiodetect`), pin values (`gpioget`), pinmux registers, I2C bus matrix (`i2cdetect`), and kernel RTC driver status.

- **Manual Power Control (GPIO P20):**
  ```sh
  pcf2129-tool power on           # gpioset gpiochip4 20=1
  pcf2129-tool power off          # gpioset gpiochip4 20=0
  pcf2129-tool power toggle 250   # Turn off for 250ms then back on
  pcf2129-tool power status       # gpioget gpiochip4 20 and 19
  ```

- **Dump RTC Registers (0x00 - 0x1B):**
  ```sh
  pcf2129-tool dump
  ```
  Dumps PCF2129 registers (0x00 - 0x1B) using `i2ctransfer` / `i2cdump`.

- **Sync System Clock from RTC:**
  ```sh
  pcf2129-tool sync
  ```
  Synchronizes Linux system time from PCF2129 using `hwclock -s`.

---

## Production RV-3032 RTC Tool (`rv3032-tool`)

The image includes `/usr/local/bin/rv3032-tool`, a production utility for detecting, writing, power-cycling, and verifying Micro Crystal RV-3032-C7 RTC chips on Soft I2C bus 5 (`/dev/rtc1`).

### Common Commands

- **Write & Verify RV-3032 Clock (Production Workflow):**
  ```sh
  # Write current system time (e.g. from NTP or local clock):
  rv3032-tool write

  # Write an explicit UTC timestamp:
  rv3032-tool write "2026-12-15 20:30:00"
  ```
  **What `write` does automatically:**
  1. Powers ON GPIO A15 (Pin 4, RV-3032 VDD Power).
  2. Verifies device presence via `i2c-tools` (`i2cget`).
  3. Programs the RTC via `/dev/rtc1` (`hwclock -w`) and direct BCD registers via `i2cset`.
  4. Reads back the initial timestamp via `hwclock -r` and raw I2C registers.
  5. Toggles GPIO A15 power **OFF** for 250 ms to test battery backup / power loss.
  6. Powers GPIO A15 back **ON** and re-reads the time to ensure timekeeping was retained.

- **Read RV-3032 Time & On-die Temperature:**
  ```sh
  rv3032-tool read
  ```
  Reads timestamp via `hwclock -r -f /dev/rtc1`, raw BCD registers, and on-die temperature sensor (0.0625 °C resolution).

- **Detect RV-3032 on Soft I2C (Bus 5):**
  ```sh
  rv3032-tool detect
  ```
  Scans Soft I2C bus 5 using `i2cdetect -y -r 5` and queries Status register 0x0D via `i2cget`.

- **Inspect Hardware & Pin Status:**
  ```sh
  rv3032-tool status
  ```
  Displays pinmux registers for Pins 1–4, GPIO A15 power state, and kernel RTC driver status.

- **Manual Power Control & Reset (GPIO A15 / Pin 4):**
  ```sh
  rv3032-tool power on           # Turn VDD power ON (3.3V)
  rv3032-tool power off          # Turn VDD power OFF (0V)
  rv3032-tool power toggle 250   # Turn off for 250ms then back on
  rv3032-tool power status       # Check GPIO A15 output status
  rv3032-tool reset              # Power-cycle RV-3032 to clear brownout and re-bind driver
  ```

- **Dump RV-3032 Registers (0x00 - 0x20):**
  ```sh
  rv3032-tool dump
  ```
  Dumps RV-3032 registers (0x00 - 0x20) using `i2cdump`.

- **Sync System Clock from RV-3032:**
  ```sh
  rv3032-tool sync
  ```
  Synchronizes Linux system time from RV-3032 using `hwclock -s -f /dev/rtc1`.

---

### Dual RTC Synchronization: Piping Date & Time Between Clocks

Piping functionality is incorporated directly into both `rv3032-tool` and `pcf2129-tool` (and is also accessible via the standalone utility `rtc-pipe` / `rtc-sync`). It calculates the exact second offset between the two RTCs, writes the source time to the destination RTC, reads back the updated time, and prints a formatted summary showing the exact changes.

- **Pipe from PCF2129 (`rtc0`) to RV-3032 (`rtc1`):**
  ```sh
  pcf2129-tool pipe              # Default direction for pcf2129-tool: rtc0 -> rtc1
  # Or explicitly:
  pcf2129-tool pipe to-rv3032
  rv3032-tool pipe from-pcf2129
  rtc-pipe rtc0 rtc1
  ```

- **Pipe from RV-3032 (`rtc1`) to PCF2129 (`rtc0`):**
  ```sh
  rv3032-tool pipe               # Default direction for rv3032-tool: rtc1 -> rtc0
  # Or explicitly:
  rv3032-tool pipe to-pcf2129
  pcf2129-tool pipe from-rv3032
  rtc-pipe rtc1 rtc0
  ```

- **Dry Run (Compare Clocks without Modifying Hardware):**
  ```sh
  pcf2129-tool pipe --dry-run
  rv3032-tool pipe --dry-run
  ```

- **Pipe Standard Input (`stdin`) or Shell Pipelines:**
  ```sh
  # Pipe PCF2129 date directly into RV-3032:
  pcf2129-tool date | rv3032-tool pipe

  # Pipe RV-3032 date directly into PCF2129:
  rv3032-tool date | pcf2129-tool pipe

  # Pipe system UTC time into either RTC:
  date -u | rv3032-tool pipe
  date -u | pcf2129-tool pipe

  # Pipe a manual timestamp string:
  echo "2026-12-21 22:30:00" | rv3032-tool pipe
  ```

- **Example Output Showing Changes:**
  ```text
  === Piping RTC Date & Time ===
  Source:      /dev/rtc0 (PCF2129AT (I2C bus 3))
  Destination: /dev/rtc1 (RV-3032-C7 (Soft I2C bus 5))

  [1/3] Source Time:
    Timestamp:     2026-12-21 22:11:48 UTC (Epoch: 1797891108)

  [2/3] Destination Before Sync:
    Timestamp:     2026-12-21 22:30:00 UTC (Epoch: 1797892200)
    Offset:        +1092 seconds (destination was 18m 12s ahead)

  [3/3] Destination After Sync:
    Timestamp:     2026-12-21 22:11:48 UTC (Epoch: 1797891108)

  === Synchronization Complete ===
  Target RTC:      /dev/rtc1 (RV-3032-C7 (Soft I2C bus 5))
  Time Changed:    2026-12-21 22:30:00 UTC  ->  2026-12-21 22:11:48 UTC
  Change Applied:  Adjusted backwards by 1092s (-18m 12s)
  ```

---

## System Configuration & Quality-of-Life (QoL) Features

- **Hostname:** `MEL110-clocksetter` (accessible over local network as `MEL110-clocksetter.local` via mDNS/Avahi).
- **Default Timezone:** CET (`Europe/Amsterdam`, UTC+1 / CEST UTC+2).
- **Time Synchronization (NTP):**
  - Board runs Chrony 4.9 (`chronyd` / `chronyc`) as default time service (`/etc/chrony.conf`).
  - **European & FOSS Time Servers:** Automatically synchronizes with European public and FOSS time servers whenever an Ethernet connection is active (`nl.pool.ntp.org`, `europe.pool.ntp.org`, German PTB Stratum 1 atomic clocks `ptbtime1.ptb.de`/`ptbtime2.ptb.de`, and Swedish Netnod `time.netnod.se`).
  - **DHCP Online Hook:** When Ethernet obtains an IP address via DHCP (`udhcpc`), Chrony is instantly signaled to poll time servers without delay (`/usr/share/udhcpc/default.script.d/50chrony`).
  - **Local Host Sync over USB:** Synchronizes against host IP `10.8.188.100` when connected via USB. A lightweight host NTP server is included: `python3 ntp_server.py` (binds to `10.8.188.100` on port 12300 for unprivileged users, or port 123 when run as root).
    - Pre-compiled standalone executables for Linux (`ntp_server-linux-x86_64`) and Windows (`ntp_server-windows-x86_64.exe`) are available in the GitHub releases (recompile with `./build_ntp_server.sh`).
  - Outgoing NTP port 123 queries to `10.8.188.100` are transparently routed to port 12300, allowing out-of-the-box synchronization without root on the host.
  - Kernel RTC sync (`rtcsync`) is enabled so the PCF2129 hardware RTC is automatically updated when NTP syncs.
- **Default Root Shell:** `/bin/bash` with `bash-completion`.
- **Default Editor:** `nano` pre-configured with line numbers, smooth scrolling, auto-indent, and syntax highlighting (`/etc/nanorc`).
- **SSH Access:** Development SSH public key pre-installed at `/root/.ssh/authorized_keys` for instant passwordless login.
- **Interactive Shell:**
  - Colored prompt displaying `root@MEL110-clocksetter:path#`.
  - Useful aliases (`ll`, `ls`, `grep`, `df`, `free`).
  - History search bound to Up and Down arrow keys via `/etc/inputrc`.
- **Pre-installed Utilities:** `i2c-tools` (`i2cdetect`, `i2cget`, `i2cset`, `i2cdump`), `libgpiod` (`gpiodetect`, `gpioget`, `gpioset`), `curl`, `busybox devmem`, `htop`, `tmux`.
- **Fast Headless Boot:** Unnecessary vendor test scripts (`S99audtest`, `S99camtest`, etc.) and unneeded display/touch drivers (`S04backlight`, `S04fb`, `S05tp`) are disabled.

---

## Building from Source

### Prerequisites (Singularity / Apptainer)

The build requires the Singularity container image `licheervnano-build.sqfs` with Perl 5.44 and host tools:

```sh
singularity shell \
  --bind "$HOME/local:$HOME/local" \
  --bind /opt/perl-5.44:/opt/perl-5.44 \
  licheervnano-build.sqfs
```

Inside the container:

```sh
source ~/local/build-env.sh
```

### One-Command Build (`cbuild`)

A build shortcut function `cbuild` is available:

```sh
cbuild
```

Or manually:

```sh
source build/cvisetup.sh
defconfig sg2002_licheervnano_sd
build_all
```

The bootable SD card image will be generated under:
`install/soc_sg2002_licheervnano_sd/images/<timestamp>-<commit>.img`

---

## Flashing to MicroSD Card

Write the generated `.img` file directly to your SD card (replace `/dev/sdX` with your card device):

```sh
sudo dd if=install/soc_sg2002_licheervnano_sd/images/<image_name>.img of=/dev/sdX bs=4M status=progress conv=fsync
```

Or flash using [BalenaEtcher](https://etcher.balena.io/) or Raspberry Pi Imager.

---

## Modifying Filesystem Post-Build

- **FAT32 Boot Partition (Partition 1):**
  ```sh
  mcopy -i install/soc_sg2002_licheervnano_sd/images/<image>.img@@1s <file> ::/
  ```

- **Ext4 Rootfs Partition (Partition 2):**
  ```sh
  ./host/mount_ext4.sh install/soc_sg2002_licheervnano_sd/images/<image>.img mountpoint
  cd mountpoint
  # Make changes
  cd ..
  sudo umount mountpoint
  ```
