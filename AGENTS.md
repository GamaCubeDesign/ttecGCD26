# AGENTS.md

Telemetry, telecommand and ADS-B payload software for the Gama Cube Design
CubeSat, CubeDesign 2026. Flight software runs on a Raspberry Pi Zero 2 W; the
ground station is an ESP32 running ESP-IDF; the link is a 433 MHz SX1278.

**Talk to the user in Portuguese.** Code, comments and DP-bound documents are
in English — see "Language" below.

## The one number that governs everything

The LoRa downlink carries **58 KB** over the 10-minute mission. The raw ADS-B
stream from 20 aircraft is **7.3 MiB**. That 129:1 gap forces onboard decoding and
aggregation, and it is the reason for most of the architecture. Before
proposing anything that moves bytes over the radio, check it against
`docs/budgets/data-budget.md`.

## Repository map

| Path | What | Target |
|---|---|---|
| `common/` | Shared packet codec: framing, CRC, TM/TC records | compiles on Pi **and** ESP32 |
| `flight/ttcd/` | Telecom daemon: pure core (`link.c`, `tc_dispatch.c`, `tm_sched.c`) + epoll shell (`main.c`) | Pi |
| `flight/radio/` | SX1278 driver over an abstract bus; Linux bus (spidev + GPIO chardev); radio backends (sx1278, udp) | Pi |
| `flight/adsbd/` | Payload daemon: supervises dump1090-fa, parses SBS, track table, NDJSON onboard record, snapshots to `ttcd`; optionally the raw AVR port for the emitter category (`avr_port`, ADR-0023); pure core (`sbs.c`, `avr.c`, `tracks.c`, `ndjson.c`, `core.c`) + epoll shell (`main.c`) | Pi |
| `flight/libipc/` | AF_UNIX SOCK_SEQPACKET transport | Pi |
| `flight/obcd/` | OBC daemon: mission modes (Figure 44), burn-wire, heaters, the DS18B20 in its own thread, and one thread owning the I²C bus shared with the AOCS ESP32 — the INA219, and the bus lent to the ESP32 during `ADVANCED_AOCS` (ADR-0017); pure core (`core.c`, `i2c_sched.c`) + epoll shell (`main.c`) (ADR-0016) | Pi |
| `flight/aocs/` | The AOCS board's ESP32 firmware, by the AOCS team: `arduino/`, the sketch as delivered on 2026-11-25 (`2026.11-OL`: detumbling and the sun vector, the Wi-Fi panel), **frozen, reference only**; `painel/status.html`, the panel's page, from which `tools/aocs/gera_pagina_h.py` generates the sketch's `pagina_html.h` byte for byte (CTest `aocs_pagina_h`); the ESP-IDF port with the I²C slave of the OBC contract comes in `idf/` | ESP32 |
| `flight/conf/` | Flight configuration per board: `obc-v2/` holds the new OBC board's `ttcd.conf`, `obcd.conf` and `config.txt` lines; `make install CONF_DIR=flight/conf/obc-v2` | Pi |
| `ground/console/` | The ground station's console: the link's ground side, the text commands and the JSON lines; portable, shared by `gs_cli` and the ESP32 (ADR-0018) | Pi / PC / ESP32 |
| `ground/esp32/` | Ground station firmware (ESP-IDF, built in Docker by `tools/esp32/idf.sh`); sends the remote commands of the on-site tests (ADR-0018). `ground/esp32-tests/` runs the portable suites on the ESP32 or in QEMU | ESP32 |
| `ground/host/` | Serial bridge to the ESP32 ground, also the operator CLI (`gs_serial.py`); the ground's ADS-B in `adsb/`: the downlink → estimator adapter (`adsb/tracks_to_ndjson.py`), the live pipeline (`adsb/pipeline.py`), the origin/destination estimator and dashboard (`adsb/estimator/`, package `adsb.estimator`, a teammate's project, merged 2026-09-28), the airport DB and the route pairs (`adsb/data/`), validation (`adsb/validation/`); tests in `tests/` (reorganised 2026-11-18, old → new paths in its README); the ground station's central page — the satellite always in view, one tab per evaluated test (ADS-B, deployment, AOCS, survival), the AOCS team's page in a slot (`web/aocs/`), in the Gama visual identity (`gs_web.py` + `web/`, `./gama ground`, `./gama sim ground\|mission`) | PC, Python |
| `tools/analysis/` | Budget calculator (`lora_budget.py`), time-on-air from logs (`toa_from_log.py`), requirement quote check, downlink emulation over full captures (`downlink_emulation.py`), the flight configuration checked wire by wire against the boards' layouts (`board_check.py`, also in CTest), what the ground's page costs the PC (`gs_web_load.py`) | PC |
| `tools/gs_cli/` | Bench ground station: the ground console on a second RA-02 or the UDP radio | Pi / PC |
| `gama`, `tools/gama/` | The bench's operating CLI (since 2026-11-21; `make` stays for build, test and analysis): `./gama net up\|down\|check`, `doctor` (PC, network, Pi, clock, `/etc/gama` against the board, SDR, radio A), `board check\|install` (a board's `flight/conf/` on the Pi, with a diff first and backups; `config.txt` lines under `[all]`), `service status\|start\|stop\|restart\|enable\|disable\|logs\|install`, `radio check` (RegVersion over SPI, with the MISO diagnosis), `link ping\|…\|all` (the radio steps, ttcd on the Pi and the ESP32 ground), `antenna check\|compare` (`sdr_check.py`, `--pi`), `esp32 port\|flash`, `pi sync\|fetch\|ssh\|stop\|reboot`, `mission [stop]` (the satellite on the Pi with the real SDR and the page here with the same length, in one command), `ground` (the page alone with the ESP32 here, found by itself; refuses while another program holds the ESP32 or the web port is taken), `deploy` (REG-07's fallback: the burn-wire fired on the Pi over ssh). When the LoRa fails (25/11), `service link ssh` puts `ttcd` on the UDP radio on the Pi's loopback (a systemd drop-in; `service link lora` removes it) and `ground --ssh` runs the ground console on the Pi, the page here talking to it over ssh, with the PC's clock for `SET_TIME`, reconnecting by itself when the ssh drops; its sessions are `ssh-mission-*` and the page says it is not RF evidence. The page's Link tab switches between the two (`flight/ttcd/gama-link` on the Pi, sudo without a password once `service install` ran). **The prefix names what is not real** (since 2026-11-24): `replay mission --input` is the Pi and radio A with aircraft from a file (API capture or synthetic), its logs in `replay-missao-*`; `sim mission\|link\|ground` is nothing physical, the UDP radio on the PC (`make sim`) or, `sim ground --session`, a recorded ground log on the page, logs under `build/` and sessions in `sim-mission-*`; each opens and closes with a `[SIM]`/`[REPLAY]` line. Output lines carry plain-text tags (`[OK]`, `[AVISO]`, `[ERRO]`, `[INFO]`), no symbols. Stdlib Python, messages in Portuguese; `probe_pi.py` runs on the Pi; sudo over ssh with a terminal, or the exact line to type. The `make` targets it replaced (`gs-web`, `pi-mission`, `sdr-*`, `service-*`, `adsbd-*`, `obcd-*`, `net-*`, `doctor`) and the flags before the prefixes went on 2026-11-24; `make` keeps what `./gama` runs underneath (`bench-*`, `mission-sat`, `sim`, `install`, `pi-sync`, `pi-fetch`, `pi-<target>`) | PC / Pi |
| `tools/bench/` | Bench procedure: one `gs_cli` command script per step, and `run_step.sh`, which starts `ttcd` afresh for each; `adsb_chain.sh`; `sim.sh` (`make sim`): the whole satellite on the PC, driven from the ground's page; `sdr_check.py` (`./gama antenna check`): the 1090 MHz antenna on the SDR alone, against the OpenSky's view, logs in `docs/vv/bancada/<date>/antena/` | Pi / PC |
| `tools/ci/` | `check_debian.sh`: `make check` on Debian 13 with the Pi's GCC 14, run by the CI (`.github/workflows/check.yml`) and by `make check-debian` | PC / CI |
| `tools/sbs_replay/` | Plays dump1090: serves SBS lines from a capture or a simulation, so `adsbd` runs without an SDR | Pi / PC |
| `tools/live_traffic/` | Real air traffic from adsb.lol (with the emitter category) around a point — UNSAM by default — in the onboard record's format, and a truth of origin and destination from OpenSky tracks; `avaliar.sh` scores the ground's estimator against it | PC |
| `Makefile` | Entry point for build, tests, bench, Pi install and PC→Pi runs (`make help`) | Pi / PC |
| `docs/adr/` | Architecture Decision Records | — |
| `docs/budgets/` | Data and link budgets (figures from `lora_budget.py`) | — |
| `docs/icd/` | Interface contracts: OBC↔AOCS I²C (`obc-aocs-i2c.md`, draft for the AOCS team); OBC↔TT&C and over-the-air not written yet | — |
| `docs/cdr/` | The delivered CDR (Design Package, v4, 2026-10-11): what the project promised. Its LaTeX source is a local, gitignored copy | — |
| `docs/relatorios/` | Dated status reports for the team, in Portuguese (HTML, self-contained); `index.html` groups them by kind and marks the current one of each group — every new report goes in it (CTest `relatorios_index`); new reports start from `modelo.html`, in the Gama visual identity (font and favicon in `assets/`) | — |
| `docs/vv/bancada/` | Hardware bench evidence: progress per roadmap stage and the Pi's setup (`README.md`), the November bench script (`roteiro-2026-11.md`), one folder per day with `notas.md` and the logs `make pi-fetch` brings back | — |
| `hardware/` | KiCad sources of the boards as fabricated (panels of 2026-10-08), one folder per board, and the `-v2` folders, not fabricated yet: `obc-v2/`, the new OBC board (schematic of 2026-10-23, layout of the TF revision of 2026-11-02), and `eps-potencia-v2/` and `aocs-v2/` (TF layouts, the same connections as fabricated, no schematic); `antenas/`, the antenna board, which carries the burn-wire's TIP120 (KiCad of 2026-10-19); `hardware/README.md` | — |

**The OBC software is ours since 2026-10-20** and is written here, in
`flight/obcd/`, in the same pure-core + epoll-shell pattern as `ttcd` and
`adsbd`. The other team's repository (`../obc`) is **frozen, reference
only**: keep its mode and event enums (already pinned
in `common/gama_tc.h`) and the transitions of the CDR's Figure 44; do not
port its main loop, wiringPi calls or fixed paths. The interface between
`obcd` and `ttcd` is defined by `common/gama_ipc.h` and ADR-0013/0014; its
ICD (`docs/icd/obc-ttec-icd.md`) is not written yet.

**The flight stack has known wiring defects.** The boards as fabricated
(`hardware/`) cannot run together: the 8 V path through the OBC's INA219, the
LoRa bus between the OBC and TT&C boards, the OBC's I²C and its TIP120 and
DS18B20 resistors. The new OBC board (`hardware/obc-v2`: schematic of
2026-10-23, layout re-routed on 2026-11-02 with the same connections; not
fabricated, no date) fixes all of them but the TIP120 base resistors
(findings A5, A6), and keeps the INA219 on the I²C bus shared with the AOCS
(ADR-0017). Pins come only from configuration files: the new board's are in
`flight/conf/obc-v2/`, and `tools/analysis/board_check.py` (in CTest) checks
them wire by wire against the stack's layouts; the example `ttcd.conf` pins
(GPIO 20/21) are the bench wiring, not the flight stack. Details:
`docs/relatorios/2026-10-22-validacao-obc.html` and `hardware/README.md`.

## Build and test

```bash
make                  # configure + build in build/ (RelWithDebInfo); -j2 on the Pi
make test             # ctest --output-on-failure; T=regex runs a subset
make check            # before any merge: test, asan (ASan+UBSan, warnings as errors), requirements
                      # on the Pi, asan is UBSan alone: ASan cannot start in its 39-bit address space
make check-debian     # the same in a Debian 13 container, with the Pi's GCC 14, as the CI runs it

make budget           # full budget tables (lora_budget.py)
make budget-check     # verifies the ADRs' figures (lora_budget.py --check, also in ctest)
make requirements     # verifies docs/requisitos.md quotes the rules verbatim

# the whole link without hardware: ttcd on the UDP radio, gs_cli as the ground
make bench-ping RADIO=udp   # one scripted bench step; ttcd is started and stopped for it
make bench-ttcd RADIO=udp   # by hand: the satellite in one terminal...
make bench-gs RADIO=udp     # ...the ground in another: ping 5, rate fast, ...

# a recorded or simulated ADS-B mission through adsbd, ttcd, the UDP radio and the ground
make adsb-chain INPUT=<capture.sbs | record.ndjson>   # real time: 10 min of mission = 10 min
make sim INPUT=<capture>    # the same satellite, operated from the ground's page (http://127.0.0.1:8080)
python3 tools/live_traffic/live_traffic.py capture --out DIR --duration 3600   # real traffic + truth
```

The `Makefile` only strings these commands together — `cmake`, `ctest`, the
scripts in `tools/` — and each still works on its own; keep it that way, so
any failure can be reproduced without make. It configures on every `make`
because that refreshes `TTEC_VERSION` (`git describe`), which every `ttcd`
log records. The bench targets drive the two RA-02 on the Pi and the UDP
radio anywhere else, and `make pi-<target>` runs any target on the Pi over
rsync and ssh; both are described in `flight/ttcd/README.md`.

`ctest` includes `test_link_sim` (both protocol sides on a simulated
half-duplex channel, virtual time), `test_ttcd_integration` and
`test_adsbd_integration` (the real binaries, real time) and
`test_adsb_chain` (`adsbd` and `ttcd` together with the ground on the UDP
radio). The protocol figures in ADR-0007 come from `test_link_sim`; if you
change link behaviour, rerun it and update the ADR's verification table.

Keep the `ttcd`, `adsbd` and `obcd` cores free of system calls (ADR-0005):
no clock reads, no sleeps, no file descriptors in `link.c`, `tc_dispatch.c`,
`tm_sched.c`, nor in `sbs.c`, `avr.c`, `tracks.c`, `ndjson.c`, `core.c`, nor in
`obcd/core.c`. Everything a core needs from the world goes through its ops
table (`ttcd_ops_t`, `adsbd_ops_t`, and the same for `obcd`).

The build must stay at **zero warnings** under `-Wall -Wextra -Wpedantic
-Wconversion -Wsign-conversion -Wstrict-prototypes`. This is not cosmetic: the
bug classes this project can least afford — a truncated length field, a sign
lost on a latitude — appear first as implicit conversions.

## Hard rules

These come from concrete defects in the previous competition's code,
`ultima_missao/`, removed from the tree on 2026-12-08 and kept in git history
(`git show ba98cdd:ultima_missao/...`). Each cites where.

1. **Never serialise a struct by casting it to `uint8_t*`.** Every multi-byte
   field goes through `common/gama_bytes.h`. The previous mission did
   `tx_send((uint8_t*)&hd, hd.length)` (`Integration.cpp:149`) and its two
   hand-maintained copies of the header had already diverged. ADR-0002.
2. **Never block in an event loop.** No `sleep()`, no blocking `recv`. The
   previous mission had `sleep(10)` inside a command handler
   (`Module.cpp:139`), stalling the whole process. `ttcd` uses `epoll` with
   `timerfd`/`eventfd`/`signalfd`.
3. **The OBC's main loop never waits.** It runs the mission modes; one
   blocking call stalls every mode transition and the heaters' sensor guard.
   The single slow read, the DS18B20's ~750 ms conversion, runs in its own
   thread (PLANO D9). The previous OBC code slept 1 s per cycle.
4. **No hardcoded paths.** Config from file plus argv override. The previous
   mission compiled `/home/pedro/adsb/...` into the binary
   (`adsb_capture.c:42-44`, the September prototype, removed on 2026-12-08;
   in history at `6045cac`).
5. **No file-based IPC with fixed names.** The previous mission's guard checked
   `sensor_data.json` (`Integration.cpp:173`) while the reader opened
   `HealthData.json` (`Integration.cpp:110`).
6. **Every rejected frame is counted, never silently dropped.** HLR-ADS-08
   requires us to quantify the loss rate.
7. **No dynamic allocation in `common/`** and no platform headers there — that
   portability is what makes one wire format impossible to get wrong on only
   one side of the link.
8. **The Pi Zero 2 W has no RTC.** Stamp with `CLOCK_MONOTONIC`; wall-clock
   time is monotonic plus an anchor that the ground sends (`SET_TIME`, on every
   contact) and `ttcd` forwards (`IPC_TIME_SET`). Nothing sets the system
   clock (ADR-0009, extending `obc/docs/log_schema.md`).

## Wire format

One codec serves both the radio and the IPC transport, so the path carrying
telecommands to the OBC is exercised by every ground-link test.

```
 ver(1) │ type(1) │ seq(2) │ len(1) │ payload(0..248) │ crc16(2)
```

All little-endian. `tests/test_vectors.c` pins the actual bytes of every
record — **if you change a field's order, width, scaling or endianness, that
test fails, and that is the point.** Never edit a vector to make it pass;
regenerate with `make vectors` (`tools/gen_vectors`) only on a deliberate
version bump, and review the diff byte by byte.

Record sizes are load-bearing for the data budget: track 20 B, roster 11 B,
HK 27 B (protocol v2, ADR-0013), stat 26 B, framing overhead 7 B. Changing
one means revising `docs/budgets/data-budget.md` and probably an ADR. The
track's `flags` byte is full since ADR-0023: bits 0-5 validity, bits 6-7 the
aircraft class (`GAMA_TRACK_CLASS_*`, 0 unknown).

## Where decisions live

Read `docs/adr/README.md` first. ADR-0003 (processing split) and ADR-0004
(radio configuration) between them determine what the mission can and cannot
do.

The mission requirements, quoted verbatim with their status and gaps, are in
`docs/requisitos.md` — check it before claiming a requirement is met, and
update its status when one changes.

**Accepted ADRs are immutable.** To change a decision, write a new ADR and mark
the old one superseded — do not edit it. Write the record at the moment the
code materialises the decision, not afterwards: the Design Package is
assembled from them.

Cite the HLR requirement identifier (`HLR-ADS-07`, `HLR-COMM-01`, ...) in a
comment at the point of code that satisfies it. The traceability matrix is
built from those.

## Language

| Artifact | Language | Why |
|---|---|---|
| Code, identifiers, comments | English | — |
| ADRs, ICDs, budgets, V&V plan | English | Rules §2 require the DP in English; these feed it nearly verbatim |
| `README.md`, `PLANO.md`, working notes | Portuguese | Team's working language |
| Replies to the user | Portuguese | — |

## Current state

**Final: `v1.0.1`, 2026-12-08 (code as of `v1.0.0`). The repository is archived.** The project
went to the on-site tests at UNSAM (24–27/11/2026) and development ended.
`RELEASE.md` is the final record: what was built, what was measured on the
bench, what was left open and who contributed; `PLANO.md`'s "Encerramento"
says how each stage ended. Everything below is the state as it was being
worked on, kept as history.

See `PLANO.md`: the decisions of 22–24/10 (D1–D12), the priority order with
dates, what is cut first if time runs short, the open questions and the
risks. As of 2026-11-05:

- **Done in software**: shared codec, IPC, `ttcd`, the ground side of the
  protocol, the SX1278 driver, the channel simulation, the bench tooling,
  `adsbd`, the ADS-B chain without hardware, the downlink adapter and the
  ground estimator; since 2026-10-24 also PLANO etapa 1: protocol version 2
  (ADR-0013), `ttcd` and `adsbd` driven by the OBC mode (ADR-0014),
  433.92 MHz and 14 dBm (ADR-0015); etapa 2, `obcd` (ADR-0016) with the Pi's
  side of the draft AOCS I²C contract (`docs/icd/obc-aocs-i2c.md`, ADR-0017:
  the bus lent to the ESP32 for its task, voltage and current "no data"
  meanwhile); since 2026-10-31 etapa 3, the ESP32 ground station (ADR-0018),
  its portable suites passing in QEMU; and the new OBC board's sources and
  flight configuration, checked wire by wire against the boards' layouts
  (`tools/analysis/board_check.py`, 2026-11-03); since 2026-11-05 the
  ground's browser interface (`ground/host/gs_web.py`, `make gs-web`) and
  the radio bench split between the Pi and the PC (`make bench SPLIT=1`);
  since 2026-11-17 real traffic with a truth (`tools/live_traffic`), the
  satellite on the PC behind the page (`make sim`), and the ground's central
  page (`ground/host/web`). 48 CTest suites (47 where Node is missing, as in
  the CI), zero warnings, clean under ASan and UBSan, and under
  ThreadSanitizer for `obcd`'s integration test. **Most of this has not run
  on the bench yet**: the script is
  `docs/relatorios/2026-11-05-roteiro-bancada.html` (summary in
  `docs/vv/bancada/roteiro-2026-11.md`); it wires the bench Pi on the new OBC
  board's GPIOs and runs the flight configuration, so that the bench
  validates the firmware for the boards.
- **Validated on the bench** (2026-10-07/09, `docs/vv/bancada/`, in
  Portuguese — **update it as each stage closes**): `make check` on the Pi
  (`pi@gamapi.local`, 64-bit Debian 13, reached through `local.mk`); the
  radio bench, all six steps at 0.8 m; dump1090-fa at 21.9% of one core;
  `adsbd` with the real SDR; the chain SDR → `adsbd` → `ttcd` → LoRa →
  ground, without track records (no aircraft position in view). On
  2026-11-05 (`docs/vv/bancada/2026-11-05/notas.md`): `make check` of the
  new code on the Pi; the ESP32 ground's portable suites, with the PC's
  counts, and its radio, after a firmware fix (`polling_start`); the OBC's
  sensors found, the burn-wire pulse (5000 ms, on a LED) and
  `ENV_SURVIVAL`. Open from that day: the DS18B20's wiring, the radio
  steps and the thermostat. Fixed in software since (2026-11-09): with no
  AOCS ESP32, `ADVANCED_AOCS` ends at once although the Pi's driver says
  EIO, not NACK (ADR-0017); a DS18B20 reading of registers no DS18B20 holds
  (all zero, which passes the CRC) is refused. On 2026-11-16
  (`docs/vv/bancada/2026-11-16/notas.md`): the antenna receives no aircraft
  (the SDR and dump1090 are fine); with `sbs_replay` in place of the SDR,
  20 simulated aircraft went through `adsbd` → `ttcd` → LoRa → ESP32 → page
  in hardware: 0 of 359 frames lost, latency p95 2.8 s, trajectory error p95
  23 m and 0.11 s. The origin/destination estimator fails without the
  emitter category, which the downlink does not carry (the SBS feed has
  none). Radio A of the bench is still on October's wiring (RESET 20, DIO0
  21); with the board's pins the ping passes but with retries (DIO0 seen
  only by the 250 ms poll). On 2026-11-22, on the assembled satellite
  (`obc-v2`, the team's antennas, no AOCS, `docs/vv/bancada/2026-11-22/notas.md`),
  radio A on the board's pins: ping 10/10 at the first attempt (281 ms),
  lost ACK recovered in 20.9 s, and two missions from the page with every
  TC acknowledged at the first attempt, 20 of 20 simulated aircraft at the
  ground, position error p95 14 m and 10 m; the flight services run the
  mission from the telecommand alone. Open: the OBC's I²C SCL reads 0 V
  even with `obcd` stopped (a short to GND, to confirm with a multimeter;
  `docs/relatorios/2026-11-22-i2c-scl-em-curto.html`), so the INA219 gives no
  data; the SDR's noise inside the room with the stack powered (−23.7 dBFS).
  On 2026-11-17, against 1 h of real traffic
  around UNSAM with a truth (`docs/vv/trafego-real/`): without the category
  — what the ground really gets — the local method gets 9 of 10
  destinations and decides no origin (5 of 6 with it); the pair method of
  ADR-0019 gets 3 of 12 origins and 0 of 3 destinations, and with it the
  combined conclusion abstains on every flight. To discuss with the
  estimator's author before PR #89 merges. On 2026-11-18 (ADR-0022, ground
  only): the "large" class inferred from kinematics and the take-off
  distance from the climb take the origin, without the category, from 0 to
  7 of 7 (17/11) and from 4 to 6 of 6 on a second capture used only to
  validate, the same as with the category; 10 of 10 on synthetic straight
  flights, no false positive on invented aircraft; the pair method is off by
  default in the page (`gs_web.py --pairs`). The category on board
  (`dump1090-fa`'s AVR port, 2 spare bits of the track flags) is ADR-0023,
  done in software on 2026-11-18 behind `avr_port` (0 by default: the flight
  as before; `make sim` and `make adsb-chain` turn it on, `AVR=0` off); the
  bench that decides whether it flies is `docs/vv/bancada/2026-11-20/roteiro.md`.
  The estimator before and after Etapa A, for the team:
  `docs/relatorios/2026-11-18-estimador-antes-depois-etapa-a.html`.
- **Priority now: the bench, then the hardware.** (1) ~~protocol version 2,
  mode-driven `ttcd`/`adsbd`, 433.92 MHz and 14 dBm~~ — done in software
  2026-10-24; (2) ~~`flight/obcd/`~~ — done in software, the Pi's side of the
  AOCS contract included; the contract waits for the AOCS team's answer
  (ICD §6); (3) ~~the ESP32 ground station, which sends the remote commands
  of the tests, and a minimal operator CLI~~ — done in software 2026-10-31;
  **now the bench** (`docs/relatorios/2026-11-05-roteiro-bancada.html`); (4) ~~CI~~ —
  `.github/workflows/check.yml`, `make check` on Debian 13 with the Pi's
  GCC 14 (locally: `make check-debian`), live once pushed; the flight image
  (`make provision`); then the new OBC board's bring-up and the validation
  of CDR Table 67.
- **Pending answers**: the AOCS team's answer to the draft I²C contract
  (another team writes that firmware; we have no access to it yet); the date
  of the new boards, and the fixes they need first
  (`docs/relatorios/2026-11-03-pendencias-placas.html`, revised after the
  meeting of 2026-11-03): the OBC board is made in-house, so its DRC errors
  against the in-house rule stand; the OBC's R2 (4.7 kΩ) in series with the
  antenna board's 220 Ω starves the burn-wire's base (proposed: 470 Ω, bench
  stage 13f); the heaters' base resistor and pull-downs. Answered 2026-10-31:
  the INA219 stays on the shared bus (ADR-0017); the organisers' test order
  cannot be known in advance.
- **ADRs**: 0007 and 0012 *Proposed*, with the bench results in their
  verification sections; 0013 to 0018 *Proposed*, tested without hardware,
  bench pending; 0010 (onboard storage) still to write.
- **The CDR** (`docs/cdr/`) is the reference for what was promised: OBC
  criteria (Table 32), TT&C per mode (Table 55), derived requirements
  TTC-01..16 (Table 65), traceability (Table 66), remaining validation
  (Table 67).
- Requirement status and open gaps: `docs/requisitos.md` (§7 lists the
  actions) — its per-requirement status is still that of 2026-09-19 (a
  header note says so); the full revision comes with the bench evidence.

## Working style for this repo

- Numbers, not adjectives. If a decision rests on a calculation, put the script
  in `tools/analysis/` so a reviewer can rerun it. `lora_budget.py --check`
  runs in CTest so the docs cannot drift from the code in silence.
- The schedule is tight (CDR delivered 2026-10-11, team tests until
  2026-11-20, on-site 2026-11-24)
  and the electronics are in hand: Pi Zero 2 W, two RA-02 modules, NooElec
  NESDR Nano 3, ESP32. The antennas (433.92 MHz and 1090 MHz dipoles with LC
  baluns) are still being characterised and will be fabricated by the team;
  COTS antennas serve for the tests meanwhile. Prefer the option that can be
  measured on the bench this week over the one that is theoretically better.
- Several defects of the previous competition's code (`ultima_missao/`, in
  git history only) are documented above and in the ADRs; do not
  reintroduce them.
