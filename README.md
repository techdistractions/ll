# Lite Link Networking

**Networking for DOS and early Windows PCs — including the IBM PC/XT.**

Lite Link is a small, experimental networking suite for 8086/8088 DOS machines, real-mode Windows and a modern Windows host. It supports RS2WiFi serial modems and native Ethernet (PicoMEM, NE2000-compatible cards and 3Com 3C509B).

[Downloads and releases](https://github.com/techdistractions/ll/releases) · [DOS commands](DOCS/DOS_COMMANDS.TXT) · [Full manual](README.TXT) · [Build instructions](BUILD.TXT)

## 0.0.30 — pre-release

- Improved **DOS 2.x** compatibility for standalone network tools and HTTP transfers; DOS 2.x is also the browser target.
- Text-mode and native graphical web browsers, with RAM-first caching, mouse and keyboard navigation, basic HTML forms and disk-space-aware downloads.
- IRC with menus, colour/mono themes, channel lists and logging.
- ANSI Telnet, interactive Gopher, Finger, WHOIS, diagnostics and native Ethernet TFTP.
- One consolidated build using Open Watcom and JWasm; GNU binutils is no longer required.

## Programs

| Program | Purpose |
| --- | --- |
| LLD | DOS file manager and HTTP GET/PUT |
| LLDNET | Network diagnostics and protocol utilities |
| LLDTEL | Telnet and Gopher |
| LLDCHAT | IRC client |
| LLDWEB | Text-mode HTTP browser: MDA, colour and high-row text modes |
| LLDWEBG | Graphical HTTP browser: CGA, Hercules, EGA and VGA |
| LLDCFG | DOS configuration editor |
| LLDTERM | Tiny serial terminal |
| LLFS | Experimental Ethernet network drive |
| LLW | Win16 client (Windows 1.x, 2.x and 3.x targets) |
| LL32 | Windows host for file transfers |
| LLDBOOTW / LLDBOOTE | Emergency serial / Ethernet downloaders |

## Quick start

1. Download and extract the binary release ZIP. For vintage-to-host file transfers, run `LL32/LL32.EXE` on the host and place shared files in `LL32/FILES`.
2. Copy the appropriate template from `CONFIG` to `LL.INI` on the vintage machine. Set the COM port/baud or Ethernet address, gateway and DNS. Set the host IP for file transfers. On DOS 2.x, keep `LL.INI` in the current directory.
3. Run the appropriate client. Examples:

```text
LLD GET http://192.168.1.8:8000/TEST.TXT TEST.TXT
LLDNET /?
LLDTEL /GOPHER HOST
LLDCHAT /CONNECT HOST NICK
LLDWEB /MONO http://frogfind.com/
LLDWEBG /VGA http://frogfind.com/
```

LLDWEBG also detects the graphics adapter automatically. Both browsers support Tab/Shift+Tab, Enter, F7 settings and F8 cache/timing diagnostics. Text mode supports `/MONO`, `/MONOPLAIN`, `/COLOR` and supported `/25`, `/28`, `/43`, `/50` modes.

## Compatibility and limitations

- 8086/8088 is the DOS CPU target. DOS 2.x improvements do **not** imply every application is qualified: the LLD interactive file manager still needs DOS 3.3+, and LLFS requires DOS 3.30.
- HTTP only; no TLS/HTTPS, JavaScript, full CSS or EMS support in the browsers. Use trusted servers and networks. Host services lack authentication/encryption; never expose them to the public internet.
- Mail is not included. Experimental VBE is disabled in standard builds.
- All 13 executable targets compiled successfully in the consolidated 0.0.30 audit. One browser timing comparison warning remains; combined runtime qualification and broad hardware testing are still outstanding.

## Building

Install Open Watcom and JWasm on the development PC, then run `MAKE` from the source root. `MAKE /CHECK` builds and generates `OUTPUT.ZIP` for development audits. Binaries are written to `DIST`. See [BUILD.TXT](BUILD.TXT) for toolchain setup.

This is a work in progress. Back up important files before experimenting.

Source is provided under the [Unlicense](LICENSE); third-party runtime components retain their own [licenses](LICENSES/THIRDPARTY.TXT).
