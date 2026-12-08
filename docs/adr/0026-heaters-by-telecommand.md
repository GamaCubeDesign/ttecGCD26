# ADR-0026: The battery heaters go on and off by telecommand only

- **Status:** Proposed
- **Date:** 2026-11-27
- **Requirements:** HLR-EPS-04 (safe battery conditions, by telemetry
  analysis), HLR-COMM-02 (housekeeping), the survival test (rules, functional
  survival after the thermal profile)
- **Supersedes:** PLANO D4's thermostat (on below 10 °C, off above 12 °C) and
  the thermostat part of ADR-0016; the rest of both stands
- **Deciders:** TT&C/OBC team

## Context

D4 (2026-10-24) put the battery heaters under a thermostat in `obcd`: on
below 10.00 °C, off above 12.00 °C, in every mode, off when the DS18B20
fails. The boards have no thermostat of their own; the heaters are a TIP120
on GPIO23 (`flight/conf/obc-v2/obcd.conf`, bus J1.11 to both battery
boards), and the temperature is the DS18B20 on the 1-Wire, GPIO17.

The team wants to operate the heaters by hand instead: the operator decides
when they heat, during the thermal test and on site, and the temperature is
there to be watched in telemetry, not to act on its own. A thermostat that
switches by itself makes the test harder to read (was it the command or the
threshold?) and, with the DS18B20 sitting next to the heater, it reacts to
the heater's own warmth rather than the battery's. A teammate's script
(`tmp/controle_termico.py`, 10/12 °C on GPIO17) did the same as D4 outside
`obcd`, on the pin the flight board gives to the 1-Wire.

The ground could not tell whether the heaters were on: no telemetry field
carried their state, only `obcd`'s log on the Pi.

## Decision

1. **Telecommand `SET_HEATER` (0x12), one byte: 0 off, 1 on.** 0x11 is
   taken by the AOCS task (ADR-0025, in progress). `ttcd` checks the
   argument (anything else is `BAD_ARGS`) and that the OBC is connected
   (`FAILED` otherwise) and forwards it on the existing `IPC_TC_EVENT` as
   one of two new events, `EV_TC_HEATER_ON` (8) and `EV_TC_HEATER_OFF` (9).
   They are not mode events: `SET_MODE` refuses them, Figure 44 has no edge
   for them, and `obcd` handles them before the mode machine, in any mode,
   without counting them as mode events.
2. **No thermostat.** The temperature alone never turns the heaters on or
   off. They start off at boot (as the burn-wire, D3) and stay as the last
   telecommand left them, across mode changes.
3. **One automatic action stays: a failed sensor turns them off.** No valid
   reading for `temp_stale_ms` (10 s) turns them off, logged once
   (`temp_fault`, then `heater` with `why: "sensor fault"`), and they stay
   off when the sensor comes back, until the ground asks again. An "on"
   without a valid reading is refused, counted (`heater_refused`) and
   logged; "off" always works.
4. **The state comes down in the housekeeping.** `IPC_TELEMETRY` grows from
   14 to 15 bytes, a flags byte (`GAMA_IPC_TEL_F_HEATER_ON`, bit 0), and the
   IPC version goes from 2 to 3. The bit is set only when the heaters are
   wanted on *and* the last write to their line succeeded: an unconfigured
   or failing GPIO does not read as heating. `ttcd` reports it as
   `GAMA_HK_F_HEATER_ON`, bit 4 of `TM_HK`'s flags, a spare bit: the HK stays
   27 bytes and the data budget does not change. The first 14 bytes of
   `IPC_TELEMETRY` are still HK's bytes 0–13, copied unchanged.
5. **Ground:** the console command `heater on|off` (gs_cli, the ESP32, and
   `./gama ground --ssh`), allowed from the page without arming, and a
   button pair on the OBC tab next to the battery temperature, showing the
   state from the last HK, never from the last click.
6. `obcd.conf`'s `heater_on_below_ccel` and `heater_off_above_ccel` are read
   and ignored, with a warning on standard error, so that an older
   `/etc/gama/obcd.conf` does not stop the OBC from starting.

## Consequences

- The battery is not protected from the cold by itself any more. If the
  link is lost with the heaters off they stay off; with them on, they stay
  on until a command or a sensor fault. This is the team's choice for the
  tests, where an operator is always watching the telemetry.
- `obcd` and `ttcd` must be installed together: an IPC version 2 peer is
  refused at HELLO (as every version change). The ESP32 ground needs a
  reflash only to send the new command over LoRa; over the SSH link the
  ground console is rebuilt on the Pi.
- The work on the AOCS task (ADR-0025, `aocs-missoes`) adds IPC frames
  without changing the version; it will have to rebase onto IPC version 3
  and the 15-byte telemetry.
- `tmp/controle_termico.py` is not used: it drove GPIO17, the flight
  board's 1-Wire line. Its retry of three failed readings is what
  `temp_stale_ms` already does in `obcd`.

## Verification

| What | Where |
|---|---|
| No temperature moves the heaters; on and off by telecommand at any temperature and in any mode; a repeated command drives the line again | `test_obcd_core` |
| "On" refused without a valid reading; a stale sensor turns them off, logged once, and they stay off after it recovers | `test_obcd_core` |
| A heater event posted as a mode event is refused | `test_obcd_core` |
| The real binary: the command logged as not driven without a line, the telemetry flag clear, a CRC failure turning them off | `test_obcd_integration` |
| `SET_HEATER` reaches the OBC as its event; bad argument, OBC absent, and `SET_MODE` with a heater event refused | `test_ttcd_core` |
| HK's flag follows `IPC_TELEMETRY`'s, and clears when the OBC goes away | `test_ttcd_core` |
| The 15-byte telemetry and IPC version 3, byte by byte | `test_vectors`, `test_ipc_codec` |
| `heater on|off` is `SET_HEATER` 1/0; anything else refused | `test_gs_console` |
| The page may send `heater on|off`; `heater_on` decoded from HK's flags | `test_gs_web` |
| On the satellite, over the SSH link: GPIO23 high and the HK flag set on "on", low on "off", off by itself with the DS18B20 removed | bench, pending |
