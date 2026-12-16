# LicheeRV Nano Build - MEL110 Clocksetter

Customized Buildroot & Linux SDK for the **Sipeed LicheeRV Nano** (Sophgo SG2002 RISC-V SoC), configured as a production image for programming and testing **NXP PCF2129AT** Real-Time Clock (RTC) modules.

---

## Hardware Pinout & Wiring

The image configures dedicated GPIO pins for communication, power switching, and ground reference with the PCF2129AT RTC:

| Pin Name | Pad Register | Mode / Function | Role | Notes |
|---|---|---|---|---|
| **GPIO P22** | `0x030010E0` (`SD1_CMD`) | Function 2 (`IIC3_SCL`) | **I2C3 SCL** | Hardware I2C Clock |
| **GPIO P23** | `0x030010E4` (`SD1_CLK`) | Function 2 (`IIC3_SDA`) | **I2C3 SDA** | Hardware I2C Data |
| **GPIO A15** | GPIO port A, line 15 | GPIO I²C | **Reference RTC SCL** | Software I²C-5 clock |
| **GPIO A27** | GPIO port A, line 27 | GPIO I²C | **Reference RTC SDA** | Software I²C-5 data |
| **GPIO P20** | `0x030010D8` (`SD1_D1`)  | Function 3 (`PWR_GPIO_20`) | **RTC VDD Power** | Switched 3.3V power pin (controlled via `gpioset`, toggled during verification) |
| **GPIO P19** | `0x030010D4` (`SD1_D2`)  | Function 3 (`PWR_GPIO_19`) | **RTC GND** | Fixed output LOW (hardware ground reference, controlled via `gpioset`) |
| **GPIO A14** | `0x03001038` (`SD0_PWR_EN`) | Function 3 (`XGPIOA_14`) | **User Activity LED** | Default system activity LED |

The fixed RV-3032-C7 reference connects to GPIO A15/A27 on the board's software I²C bus; keep it electrically separate from the PCF2129 on hardware I²C-3. Both RTCs use address `0x51`. Power the reference from a stable, always-on supply rather than the switched PCF2129 VDD on GPIO P20, and use a common ground. The PCF2129 remains `/dev/rtc0` for production flashing, and the RV-3032 is exposed as `/dev/rtc1` (for example, `hwclock -f /dev/rtc1 -r`). Add suitable pull-ups to the I²C voltage rail.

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

### GitHub Release Builds

Pushing a version tag matching `v*` (for example, `v1.2.0`) starts the Linux
AMD64 build workflow. It builds the LicheeRV Nano image and publishes the
generated images and firmware binaries as assets on that GitHub Release.
The same workflow can be run manually from the Actions tab; manual runs upload
the outputs as a workflow artifact without publishing a release.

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
