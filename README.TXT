LITE LINK 0.0.37
================

Lite Link is a small networking suite for DOS and early Windows PCs.
Use a modern Windows PC running LL32 to exchange files with a vintage PC.
The clients can use an RS2WiFi serial modem or supported native Ethernet
hardware (NE2000-compatible, PicoMEM and 3Com 3C509B).

This is a work in progress. Nothing is guaranteed to work. Hardware,
firmware and Windows versions vary. Keep backups of important files.
Use only on a trusted private LAN: the protocols do not provide TLS,
authenticated access or protection against malicious modification.
CRC32 detects accidental corruption only.

1. WHAT IS INCLUDED
-------------------

LL32\LL32.EXE    Windows host (32-bit executable; modern Windows)
LLD\LLD.EXE      DOS file manager and HTTP transfer tools
LLD\LLDNET.EXE   DOS network diagnostics and protocol utilities
LLD\LLDTEL.EXE   DOS Telnet and Gopher client
LLD\LLDCHAT.EXE  DOS IRC client
LLD\LLDWEB.EXE   DOS text-mode web browser
LLD\LLDWEBG.EXE  DOS graphical web browser
LLW\LLW.EXE      Windows 1.x, 2.x and 3.x client (Win16)
LLD\LLDCFG.EXE   DOS offline client configuration editor
LLD\LLDTERM.COM  Small DOS RS2WiFi terminal
LLFS\LLFS.EXE    Experimental DOS network drive, Ethernet only
BOOT\WIFI\LLDBOOTW.COM  Emergency RS2WiFi file downloader
BOOT\ETH\LLDBOOTE.EXE  Emergency native Ethernet file downloader
CONFIG\*.INI     Commented client configuration templates
SIZES.TXT       Exact executable sizes (local build)
DOS_COMMANDS.TXT  Current DOS commands
RELEASE_NOTES.TXT Changes and qualification status

DOS clients target 8086/8088. DOS 2.x support is an important new
target for standalone network utilities, HTTP transfers and browsers.
On DOS below 3.30, keep LL.INI in the current directory. LLD now
permits DOS 2.0+ file management; remote DOS jobs require DOS 3.3+.
On DOS below 3.30 LLD checks and recovers BIOS clock progress before
opening RS2WiFi and honours IRQRX/IRQTX. Set both OFF for polling.
LLW file creation has a DOS 2.x fallback. LLFS requires actual DOS 3.30.

0.0.37 is the hardware-qualified baseline for file transfers on the
Sharp PC-7100 (8088), DOS2X reporting DOS 2.11, LPTSTORE CompactFlash,
and Windows 2.03 real mode with RS2WiFi at 9600 baud. LLD transfers
passed in both directions; Sharp-to-PC measured 451 B/s with CRC32
verified. LLW transfers worked with the CF enabled, at approximately
200 B/s as reported by the hardware tester. The DOS IRQ path is frozen
and LLW retains conservative Windows COMM pacing for reliability.

Other DOS 2.x implementations, Windows 1.01/3.0, other machines and
all ancillary utilities remain design targets, not exhaustively qualified.
All 13 executables built successfully on 2026-12-12; two existing
browser warnings remain. See QUALIFICATION.TXT for evidence and scope.

2. QUICK START: WINDOWS HOST
----------------------------

Extract the binary ZIP to a writable folder, e.g. C:\LITELINK.
Open LL32\LL32.EXE. The supplied LL32\LL.INI is the private HOST
configuration; do not transfer it to a client.

LL32 serves files from LL32\FILES by default. Copy any files you want
available to vintage clients into that directory. The host listens on
TCP 21210 for LLD, LLW and LLFS. Permit that port through the Windows
firewall on private networks only. Note the host's LAN IPv4 address
(ipconfig in a Windows command prompt).

For emergency downloads or HTTP utilities, use Bootstrap > Start HTTP
server (8000). HTTP uploads and LL.INI downloads are disabled by default.
Enable them only when needed. Do not expose either port to the internet.
The LOCAL pane includes file sizes and CRC32 checksums. Select files to
copy between the host and connected client. The standalone host log defaults to
AUMGR.LOG; LLSTART.LOG reports startup problems.

3. CREATE A CLIENT LL.INI
-------------------------

Choose one of these files from CONFIG and copy it as LL.INI beside
LLD.EXE, LLW.EXE or LLFS.EXE (on DOS 2.x use the current directory):

  RS2WIFI.INI  Serial Wi-Fi modem, configured and connected to Wi-Fi.
  PICOMEM.INI  PicoMEM NE2000 emulation.
  NE2000.INI   Native NE2000-compatible Ethernet card.
  3C509.INI    3Com EtherLink III.

Edit SHELL.HOST to match the LL32 PC. For Ethernet, set a unique client
IP, subnet mask, gateway, DNS and actual adapter I/O address. For serial,
set COM and BAUD to match the modem. Example addresses in the templates
are placeholders, not automatically allocated. Never reuse an active IP.

You can edit LL.INI using a text editor, LLDCFG on DOS, or Profiles in
LL32. In LL32, choose a template, edit it, save a named profile, then
Publish LL.INI to copy the client profile into the serving root. Enable
LL.INI downloads under Bootstrap if using HTTP to retrieve it. Profiles
are saved in PROFILES beside the serving directory, outside that root.

DOS example (LLDCFG in the same directory as LL.INI):

  LLDCFG
  CFG> NETWORK.BAUD=19200
  CFG> NETWORK.PACE=0
  CFG> SHELL.HOST=192.168.1.8
  CFG> SAVE

Use SHOW to display the profile, KEYS for recognized keys and QUIT to
cancel. LLDCFG NAME.INI edits a named file in the current directory.
SAVE asks for confirmation and retains the previous file as .BAK.
LLDCFG edits text only: it does not change a modem's actual baud rate
or Ethernet hardware settings. Restart clients after changing LL.INI.

4. USING THE CLIENTS
--------------------

LLD (DOS)
  Run LLD to open the two-pane file manager. Tab changes pane; Enter
  opens a directory; Backspace goes up; Space/Insert selects a file.
  F2 refresh, F5 copy, F6 rename, F7 create folder, Del delete, F10 exit.
  The status line displays transfer time and B/s. See AGENT.LOG.
  Run LLD /? for supported command-line operations. Examples:

    LLD GET http://192.168.1.8:8000/TEST.TXT TEST.TXT
    LLD GET http://192.168.1.8:8000/TEST.TXT TEST.TXT /CRC32=1234ABCD
    LLD PUT TEST.TXT http://192.168.1.8:8000/TEST.TXT
    LLDNET /TIME /CHECK
    LLDNET /TIME /SET
    LLDNET /NIC
    LLDNET /DIAG
    LLDTERM 2 9600

  Replace example addresses and CRC32 with real values. GET requires a
  new output filename. PUT requires uploads enabled on the host. Only
  HTTP, not HTTPS, is implemented. Exit other networking programs first.
  Batch jobs can use IF ERRORLEVEL 1 GOTO FAILED (nonzero = failure;
  detailed error codes vary by command). TIME /SET changes the DOS clock.

LLDNET / LLDTEL / LLDCHAT (DOS)
  Run LLDNET /? for diagnostics and protocol commands (Finger, WHOIS,
  Ethernet TFTP, TCP, ping and time). LLDTEL /TELNET HOST [PORT] opens
  a basic ANSI terminal; LLDTEL /GOPHER HOST opens a menu browser.
  LLDCHAT /CONNECT HOST NICK [PORT] opens IRC. F10 opens its menu;
  F9 Settings, Alt+L channel list, /LOG ON enables logging.
  See DOS_COMMANDS.TXT and DOCS/W13B_IRC_INTERFACE.TXT in source.

LLDWEB / LLDWEBG (DOS, experimental HTTP browsers)
  LLDWEB /MONO http://frogfind.com/
  LLDWEB /MONOPLAIN /25 http://frogfind.com/
  LLDWEB /COLOR /50 http://frogfind.com/
  LLDWEBG /VGA http://frogfind.com/
  LLDWEBG http://frogfind.com/  (automatic graphics detection)
  Text: /25, /28, /43, /50 where supported; /MONOPLAIN uses one
  attribute. Graphics: /CGA, /HERC, /EGA, /VGA or /AUTO.
  Tab/Shift+Tab and Enter navigate links; optional DOS mouse driver.
  Alt or Ctrl+B/N/O/R/S/U/Q selects Back/Next/Open/Reload/Search/
  Setup/Quit. F7 Settings, F8 cache/timing diagnostics. RAM-first
  cache uses available conventional memory; EMS is not supported.
  HTML and HTTP GET forms only (no TLS, JavaScript, full CSS or
  inline images). Download dialog checks local space and uses new
  DOS filenames. Use trusted servers and do not run untrusted files.
  Network settings come from LL.INI. Browser preferences are stored
  in LLDWEB.INI or LLDWEBG.INI in the current directory.

LLW (Win16)
  Start LLW.EXE from Windows with LL.INI beside it. The shell attempts
  to connect after a five-second countdown; click Connect during the
  countdown to cancel. Select files in either pane, then Send or Get.
  Use MkDir, Kill or Rename for local file operations. The Show Log
  checkbox reveals the scrolling log when needed. F7 opens HTTP tools;
  F8 opens the terminal when RS2WiFi is selected. Disconnect first before
  using these utilities. LLWIN.LOG contains transfer and error details.

LLDTERM (DOS)
  LLDTERM [COM] [BAUD], e.g. LLDTERM 2 9600. Defaults: COM2, 9600.
  F2 sends ATE0, F3 toggles local echo, F4 changes the local UART baud,
  F10 exits. Changing the local baud does not change the modem's baud.
  Make sure the modem and PC agree. Supported rates: 1200, 2400, 4800,
  9600, 19200, 38400. COM1-4 are accepted by the terminal.

LLFS (DOS, experimental)
  Use a native Ethernet profile with [FILESYSTEM] settings. Run LLFS to
  mount the configured drive. Use a free drive letter and start with
  READONLY=ON. Do not run other NIC applications while LLFS is mounted.
  Switch to a local drive, close files and run LLFS /U to unmount.
  This is experimental; do not use it with irreplaceable data.

5. EMERGENCY DOWNLOADS (NO LL.INI REQUIRED)
------------------------------------------

Copy just the appropriate bootstrapper to a DOS disk. Start LL32's HTTP
server and put the requested file in the serving root. Use a DOS 8.3
filename and ensure the destination file does not already exist.

RS2WiFi:
  LLDBOOTW COM HOST-IP FILE BYTES CRC32 [9600|19200]
  Example: LLDBOOTW 2 192.168.1.8 TEST.TXT 100 1234ABCD 19200
  Replace 100 and 1234ABCD with the exact length and CRC32 shown in
  LL32's LOCAL listing. Both are required. The modem must be configured
  to the specified baud, already on Wi-Fi. Default baud is 9600.

Native Ethernet (same subnet, no packet driver):
  LLDBOOTE NIC BASE LOCAL-IP MASK HOST-IP FILE [CRC32]
  NIC: 0=NE2000, 1=PicoMEM, 2=3C509B; BASE is hex without trailing h.
  Example:
  LLDBOOTE 1 320 192.168.1.20 255.255.255.0 192.168.1.8 TEST.TXT
  Supply the optional eight-digit CRC32 for better integrity checking.
  The local IP must be unused and both machines on the same subnet.

Both tools retrieve one file from the host on TCP 8000. A successful
transfer is not evidence that an arbitrary downloaded EXE is safe to run.

6. LL.INI CLIENT REFERENCE
--------------------------

Format: ASCII (DOS CRLF recommended), at most 2046 bytes for the common
shell parser. Use uppercase sections/keys, one key=value per line, no
spaces around '=' and no indentation. Blank lines and full-line ';' or
'#' comments are supported; no inline comments. Do not duplicate keys.
The templates use the common supported subset; not every tool uses every
setting. Keep passwords and secrets out of profiles you publish.

[NETWORK]
NIC         RS2WIFI, NE2000, PICOMEM, 3C509 (or 3C509B).
NICBASE     Ethernet I/O, hex 200-3E0. NE2000/PicoMEM: 20h aligned.
            Match hardware; e.g. 320 means 320h, not decimal 320.
IRQ         0-15, advisory hardware IRQ; Ethernet uses polling.
IDPORT      3C509 ID port, hex 100-1F0, 10h aligned (e.g. 110).
MACFORMAT   AUTO, PACKED, DOUBLED. PicoMEM template: PACKED.
MAC         Optional unicast MAC, six colon-separated hex bytes.
IP          Unique static client IPv4 address (Ethernet).
NETMASK     Dotted-decimal IPv4 subnet mask (Ethernet).
GATEWAY     Router IPv4 address (Ethernet).
DNS         DNS server IPv4 address (Ethernet).
COM         1 or 2 for RS2WiFi client. Match the physical port.
BAUD        1200, 2400, 4800, 9600, 19200, 38400. Both ends must
            match; 9600 is conservative. 19200 with PACE=1 has
            worked on an XT. 38400 is experimental for DOS; a
            Windows COMM driver may reject it.
PACE        RS2WiFi byte delay, 0-20 ms. 0 for DOS IRQ transport.
            LLW uses Windows COMM and a conservative minimum of 4 ms.
IRQRX       ON/OFF (DOS only; default ON).
IRQTX       ON/OFF (DOS only; default ON).
            0 may cause dropped bytes or failed transfers on an XT.
RXPACK      128 or 256; 128 portable, 256 optional DOS setting.
            LLW retains its 128-byte receive packet limit.
TIMEOUT     2-300 seconds (use <=60 for LLFS compatibility).
RETRIES     0-5 for common utility compatibility.
RETRYDELAY  0-60 seconds.
BLOCKSIZE   File transfer block, 128, 256 or 512 bytes; not RXPACK.

[SHELL]
MODE        MANAGER (interactive), AGENT (remote control).
HOST        LL32 IPv4 address on your LAN.
PORT        TCP 1-65535, normally 21210 (not HTTP port 8000).
ROOT        Nonempty share name, up to 63 chars; normally FILES.
REQUEST     Optional requested DOS 8.3 filename; normally empty.

[EXECUTION]
ALLOWRUN    OFF (recommended), ON permits remote execution.
JOBMEM      OFF or ON; keep OFF unless required by a workflow.
RUNTIMEOUT  Optional legacy job setting, 0-65535; normally omit.
OUTPUTLIMIT Optional legacy job setting, 0-65535; normally omit.

[TIME]
SERVER      NTP server hostname, 1-253 chars, e.g. pool.ntp.org.
PORT        NTP UDP port, normally 123 (1-65535).
UTCOFFSET   Signed minutes from UTC, -720 to 840 (0 = UTC,
            600 = Brisbane). Adjust yourself for daylight saving.

[GET]
MAXKB       HTTP download limit in KiB, 1-65535. Template 16384.

[FILESYSTEM] (LLFS only, native Ethernet)
DRIVE       Free DOS drive letter C-Z, within LASTDRIVE.
SHARE       Share name, normally FILES.
READONLY    ON (recommended) or OFF. Host must also permit writes.
TIMEOUT     2-60 seconds.

[ISO]
ENABLED     OFF. Reserved; not implemented.

7. LL32 HOST LL.INI (PRIVATE)
----------------------------

This is a separate configuration file beside LL32.EXE. Do not publish
it as a client profile. The supplied template omits ROOT and LOG so
LL32 uses FILES and AUMGR.LOG beside the executable. That FILES folder
must exist. If overriding paths, use absolute paths and create ROOT.

[HOST]
BIND        Local IPv4 listener address; 0.0.0.0 = all interfaces.
PORT        Peer TCP port 1-65535, normally 21210.
ROOT        Optional serving directory path, <=239 bytes.
LOG         Optional log file path.
READONLY    ON (default) or OFF; controls LLFS write permission.

[NETWORK]
TIMEOUT     2-300 seconds.
BLOCKSIZE   128, 256 or 512 bytes.

8. IF SOMETHING DOES NOT WORK
-----------------------------

* Check LL32 is running, both IP addresses are correct and firewall
  rules permit the required LAN ports. HTTP must be enabled separately.
* Check the selected NIC, Ethernet base or COM port and modem baud.
* Try 9600 baud and PACE=4 for serial problems. Change one setting at a
  time. A Windows COMM error can mean the baud rate is unsupported.
* Try the standalone bootstrapper to isolate the network from LL.INI.
* PicoMEM may need a power cycle after a crash/warm reset.
* Check AGENT.LOG, LLWIN.LOG, AUMGR.LOG (or configured LOG) and LLSTART.LOG for details.
* Use copies of disposable files for tests, check CRC32 and keep backups.

9. SOURCE AND LICENSE
---------------------

The project source is provided under the Unlicense (see LICENSE).
Third-party runtime code is subject to its own license. Open Watcom
runtime portions are available under the Sybase Open Watcom Public
License; source: https://github.com/open-watcom/open-watcom-v2/tree/master/bld/clib
License: https://spdx.org/licenses/Watcom-1.0.html
See LICENSES\WATCOM.TXT for the complete license. No compiler or developer toolchain
is bundled. To compile the source checkout, see BUILD.TXT and run MAKE.
