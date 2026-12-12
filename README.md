# Lite Link Networking

**Connect your DOS and early Windows PCs to a modern network.**

Lite Link is a lightweight networking suite designed for 8086/8088 PCs, including the IBM PC/XT. Transfer files between vintage and modern computers, connect to retro internet services and browse simple HTTP websites using an RS2WiFi serial modem or native Ethernet, without a DOS packet driver.

[**Download latest release**](https://github.com/techdistractions/ll/releases/latest) · [User manual](README.TXT) · [LL.INI configuration guide](LLINI.TXT) · [DOS command reference](DOCS/DOS_COMMANDS.TXT)

## Features

- **DOS 2.0+ support** — DOS file management, HTTP transfers and networking utilities.
- **RS2WiFi** — Wi-Fi via serial, with interrupt-driven RX and TX on standard DOS COM1/COM2 and configurable polling fallback.
- **Native Ethernet** — NE2000-compatible adapters, PicoMEM and 3Com 3C509B.
- **File transfers** — two-pane file managers for DOS and early Windows, with CRC32 integrity checks, progress, throughput and ETA.
- **Internet services** — ANSI Telnet, Gopher, IRC, Finger, WHOIS, HTTP and network diagnostics.
- **Web browsers** — text and graphical modes, including MDA, CGA, Hercules, EGA and VGA as applicable.
- **Emergency downloads** — standalone serial and Ethernet bootstrap utilities.
- **Network drive** — experimental native Ethernet remote filesystem.

## System requirements

| Role | Program | Requirements |
| --- | --- | --- |
| Windows host / server | LL32 | Modern Windows PC with 32-bit x86 Win32 application support; Windows 10/11 recommended |
| DOS guest | LLD and DOS utilities | 8086/8088 or later, DOS 2.0 or later |
| Vintage Windows guest | LLW | Windows 1.01, 2.03 or 3.0 real mode on a compatible DOS PC |
| DOS network drive | LLFS | DOS 3.30 or later, native Ethernet |

The host requires an IPv4 LAN, writable file storage and private-network firewall access to TCP port 21210 (8000 for optional HTTP). Guests require sufficient conventional memory and disk space for the selected program and either supported Ethernet hardware or a configured RS2WiFi modem. LLW serial transfers use the Windows COMM driver. Remote DOS job execution requires DOS 3.30 or later.

## Getting started

1. Download the [binary distribution](https://github.com/techdistractions/ll/releases/latest) and extract it to a writable folder on the modern PC.
2. Run `LL32/LL32.EXE` and put files to share in `LL32/FILES`.
3. On the vintage PC, copy the appropriate client program and one of the supplied `CONFIG` templates as `LL.INI`: RS2WIFI, NE2000, PICOMEM or 3C509.
4. Set `HOST` in the guest's `[SHELL]` section to the modern PC's LAN IP address. Match the COM port and baud rate or configure the Ethernet adapter. Create the configured local `ROOT` directory (the templates use `FILES`).
5. Launch LLD from DOS or LLW from vintage Windows. On DOS 2.x, keep LL.INI in the current directory.

**The host and guest use different LL.INI files.** See the [complete configuration reference](LLINI.TXT) for settings, examples and troubleshooting.

For accelerated RS2WiFi transfers in LLD on standard COM1 (3F8h/IRQ4) or COM2 (2F8h/IRQ3), the guest's `[NETWORK]` settings are:

```ini
IRQRX=ON
IRQTX=ON
PACE=0
```

If necessary, switch to polling with both IRQ options OFF and PACE=10. LLW uses Windows COMM instead of the DOS IRQ handler.

## Applications

| Program | Purpose |
| --- | --- |
| LL32.EXE | Modern Windows file-transfer host |
| LLD.EXE | DOS file manager and HTTP GET/PUT |
| LLW.EXE | Vintage Windows file-transfer client |
| LLDNET.EXE | Network diagnostics, time, Finger, WHOIS and Ethernet TFTP |
| LLDTEL.EXE | ANSI Telnet and interactive Gopher |
| LLDCHAT.EXE | IRC client with menus, themes and logging |
| LLDWEB.EXE | Text-mode HTTP browser |
| LLDWEBG.EXE | Graphical HTTP browser |
| LLDCFG.EXE | DOS configuration editor |
| LLDTERM.COM | Standalone serial terminal |
| LLFS.EXE | Experimental Ethernet network drive |
| LLDBOOTW.COM | RS2WiFi emergency downloader |
| LLDBOOTE.EXE | Native Ethernet emergency downloader |

## Hardware tested

Version 0.0.37 has been tested on a physical Sharp PC-7100 (8088), using DOS2X, LPTSTORE CompactFlash, Windows 2.03 and RS2WiFi at 9600 baud.

| File-transfer mode | Observed throughput |
| --- | ---: |
| DOS IRQ (LLD, Sharp to host) | 451 B/s |
| Windows COMM (LLW) | ~200 B/s |
| DOS polling (earlier 0.0.36 test) | 70 B/s |

Bidirectional DOS file transfers and Windows file transfers were confirmed. Other hardware and OS combinations may vary; these figures are not universal performance guarantees.

## Documentation

- [User manual and installation](README.TXT)
- [LL.INI settings and examples](LLINI.TXT)
- [DOS commands and shortcuts](DOCS/DOS_COMMANDS.TXT)
- [Release highlights](DOCS/USER_RELEASE_NOTES.TXT)
- [Downloads and release history](https://github.com/techdistractions/ll/releases)

## Limitations

Use Lite Link on trusted private networks only. Host services do not provide authentication or encryption. HTTP browsers support basic HTTP/HTML, not HTTPS, JavaScript or full CSS. LLFS is experimental; keep backups. Mail is not included. Windows and DOS support varies by application and hardware.

## Source and building

Source is available under the [Unlicense](LICENSE). Third-party runtime components retain their own [licenses](LICENSES/THIRDPARTY.TXT).

Build using Open Watcom and JWasm on a Windows development PC. Run `MAKE` to produce binaries in `DIST` and a separate `OUTPUT.ZIP` build audit. See [BUILD.TXT](BUILD.TXT).
