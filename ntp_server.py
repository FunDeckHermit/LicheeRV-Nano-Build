#!/usr/bin/env python3
"""
Simple Python NTP Server for LicheeRV Nano (SG2002) MEL110-clocksetter.
Serves NTPv4 time queries over UDP.
"""

import argparse
import socket
import struct
import sys
import time

# Difference between NTP epoch (1900-01-01) and Unix epoch (1970-01-01) in seconds
NTP_DELTA = 2208988800


def system_to_ntp(t: float) -> bytes:
    """Convert Unix timestamp (seconds since 1970) to 64-bit NTP timestamp."""
    ntp_time = t + NTP_DELTA
    seconds = int(ntp_time)
    fraction = int((ntp_time - seconds) * (1 << 32))
    return struct.pack("!II", seconds, fraction)


def ntp_to_system(data: bytes) -> float:
    """Convert 64-bit NTP timestamp to Unix timestamp."""
    seconds, fraction = struct.unpack("!II", data)
    return float(seconds) + float(fraction) / (1 << 32) - NTP_DELTA


def run_ntp_server(host: str = "10.8.188.100", port: int = None, verbose: bool = True):
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    candidate_ports = [port] if port is not None else [123, 12300]
    bound = False
    for p in candidate_ports:
        try:
            sock.bind((host, p))
            port = p
            bound = True
            break
        except PermissionError:
            if port is not None:
                print(f"Error: Permission denied binding to {host}:{p}. Run as root or choose a port >= 1024.", file=sys.stderr)
                sys.exit(1)
        except Exception as e:
            if port is not None:
                print(f"Error binding to {host}:{p}: {e}", file=sys.stderr)
                sys.exit(1)

    if not bound:
        print(f"Error: Failed to bind to {host} on ports {candidate_ports}", file=sys.stderr)
        sys.exit(1)

    print(f"[*] Python NTP Server listening on {host}:{port} (UDP)")
    print(f"[*] Reference Clock: Host System Time (UTC: {time.strftime('%Y-%m-%d %H:%M:%S', time.gmtime())})")
    print("[*] Ready for incoming NTP queries...\n")

    while True:
        try:
            data, addr = sock.recvfrom(1024)
            recv_time = time.time()
            if len(data) < 48:
                if verbose:
                    print(f"[-] Dropping malformed NTP packet ({len(data)} bytes) from {addr}")
                continue

            # Parse client header
            first_byte = data[0]
            leap = (first_byte >> 6) & 0x03
            version = (first_byte >> 3) & 0x07
            mode = first_byte & 0x07

            if mode != 3:  # Mode 3 = Client request
                if verbose:
                    print(f"[-] Ignoring non-client NTP packet (mode={mode}) from {addr}")
                continue

            client_poll = data[2]
            # Client's transmit timestamp (bytes 40..48) becomes our origin timestamp
            orig_timestamp = data[40:48]

            # Construct server response packet (NTPv4, Mode 4 Server, Stratum 1 Primary)
            # Byte 0: LI=0 (no warning), VN=version (or 4), Mode=4 (server)
            resp_version = version if version in (3, 4) else 4
            resp_first_byte = (0 << 6) | (resp_version << 3) | 4
            stratum = 1  # Primary reference
            poll = client_poll
            precision = -20  # ~1 microsecond precision (signed 8-bit int: -20 = 0xEC)

            root_delay = 0
            root_dispersion = 0x00000020  # Minimal dispersion (~0.5ms)
            ref_id = b"LOCL"  # Uncalibrated local clock

            ref_timestamp = system_to_ntp(recv_time)
            recv_timestamp = system_to_ntp(recv_time)
            trans_time = time.time()
            trans_timestamp = system_to_ntp(trans_time)

            header = struct.pack(
                "!BBbbII4s",
                resp_first_byte,
                stratum,
                poll,
                precision,
                root_delay,
                root_dispersion,
                ref_id,
            )

            packet = header + ref_timestamp + orig_timestamp + recv_timestamp + trans_timestamp
            sock.sendto(packet, addr)

            if verbose:
                client_time_str = "N/A"
                try:
                    c_sec, _ = struct.unpack("!II", orig_timestamp)
                    if c_sec > NTP_DELTA:
                        client_time_str = time.strftime('%Y-%m-%d %H:%M:%S UTC', time.gmtime(ntp_to_system(orig_timestamp)))
                except Exception:
                    pass
                print(f"[+] NTP Response sent to {addr[0]}:{addr[1]} | Client sent: {client_time_str} | Server time: {time.strftime('%Y-%m-%d %H:%M:%S UTC', time.gmtime(trans_time))}")

        except KeyboardInterrupt:
            print("\n[*] Stopping NTP server.")
            break
        except Exception as e:
            print(f"[-] Error handling packet: {e}", file=sys.stderr)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Simple Python NTP Server")
    parser.add_argument("--host", default="10.8.188.100", help="IP address to bind (default: 10.8.188.100)")
    parser.add_argument("--port", type=int, default=None, help="UDP port to bind (default: 123 if root, otherwise 12300)")
    parser.add_argument("--quiet", action="store_true", help="Quiet mode (suppress per-request logging)")
    args = parser.parse_args()

    run_ntp_server(host=args.host, port=args.port, verbose=not args.quiet)
