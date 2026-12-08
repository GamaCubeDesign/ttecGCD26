# Architecture Decision Records

Every architectural decision in this repository is recorded here, in English,
as a numbered immutable document.

## Why these exist

Three reasons, in order of importance to the project:

1. **The competition scores it.** CubeDesign 2026 requires design decisions to
   be justified against performance, cost and complexity trade-offs
   (HLR-COST-02), requires the communication architecture to be "defined,
   justified and consistent" (HLR-COMM-03), requires the processing
   architecture to be justified (HLR-ADS-04), and awards a prize for technical
   documentation judged on "clarity, traceability and professional standard".
2. **The Design Package is assembled from them.** An ADR written at the moment
   the code materialises the decision needs no archaeology later. An ADR
   written the week before submission is a reconstruction, and reads like one.
3. **Several teams, one satellite.** The OBC software moved into this
   repository on 2026-10-20, but the AOCS firmware, the boards and the EPS
   are other teams' work. A written decision with a stated rationale is what
   keeps the pieces from drifting apart.

## Process

- One decision per record. If a record needs "and", it is probably two.
- Copy `0000-template.md`, take the next free number, never reuse a number.
- Records are **immutable once Accepted**. To change a decision, write a new
  ADR and set the old one to `Superseded by ADR-NNNN`. The superseded record
  stays in the repository: the reasoning that was once correct is evidence,
  and reviewers ask why something changed.
- Cite the HLR identifiers the decision serves. The traceability matrix in
  `docs/vv/` is generated against these.
- Numbers, not adjectives. If the decision came from a calculation, the script
  that produced it belongs in `tools/analysis/` so a reviewer can rerun it.

## Index

| # | Title | Status | Requirements |
|---|-------|--------|--------------|
| [0001](0001-record-architecture-decisions.md) | Record architecture decisions | Accepted | HLR-SYS-01, HLR-COST-02 |
| [0002](0002-flight-software-language.md) | C11 for flight and ground software | Accepted | HLR-SW-01, HLR-SYS-01 |
| [0003](0003-processing-split-onboard-vs-ground.md) | Hybrid processing split at the track-state boundary | Accepted | HLR-ADS-04, HLR-ADS-05, HLR-ADS-08 |
| [0004](0004-lora-phy-configuration.md) | LoRa PHY configuration and rate profiles | Accepted; frequency and power superseded by 0015 | HLR-COMM-03, HLR-ADS-08 |
| [0005](0005-process-architecture-and-fault-isolation.md) | Separate processes for telecom and payload, with ttcd as the hub | Accepted | HLR-GEN-03, HLR-COMM-01, HLR-ADS-05 |
| [0006](0006-obc-ttec-ipc-transport.md) | AF_UNIX SOCK_SEQPACKET for inter-process communication | Accepted | HLR-COMM-01, HLR-COMM-02, HLR-GEN-03 |
| [0007](0007-ota-frame-format-and-arq.md) | Link protocol — framing, medium access, acknowledgement and rate change | **Proposed** | HLR-COMM-01, HLR-COMM-03, HLR-ADS-07, HLR-ADS-08 |
| [0008](0008-adsb-receive-chain-ownership.md) | The payload daemon owns the SDR, through dump1090-fa | Accepted | HLR-ADS-01, HLR-ADS-02, HLR-ADS-04 |
| [0009](0009-time-reference-and-synchronisation.md) | Monotonic clocks everywhere, one wall-clock anchor from the ground | Accepted | HLR-ADS-07, HLR-ADS-08, HLR-SW-02 |
| [0011](0011-documentation-language.md) | English for Design Package documents, Portuguese for working notes | Accepted | REG-04, HLR-SYS-01 |
| [0012](0012-hardware-access-through-kernel-interfaces.md) | Radio hardware through the kernel's spidev and GPIO character device | **Proposed** | HLR-COMM-01, HLR-COMM-03 |
| [0013](0013-protocol-version-2.md) | Protocol version 2 — battery temperature, "no data" values, roster and mode over IPC | **Proposed** | HLR-COMM-02, HLR-EPS-04, HLR-ADS-05, HLR-ADS-08, HLR-GEN-03 |
| [0014](0014-ttc-driven-by-obc-mode.md) | The OBC's mission mode drives ttcd's telemetry and adsbd's decoder | **Proposed** | HLR-GEN-03, HLR-ADS-05, HLR-ADS-08, HLR-SW-01 |
| [0015](0015-carrier-frequency-and-flight-power.md) | 433.92 MHz carrier and 14 dBm flight power | **Proposed** | HLR-COMM-03, HLR-ADS-01 |
| [0016](0016-obc-software-as-obcd.md) | The OBC software is obcd, a third process built like ttcd and adsbd | **Proposed** | HLR-SW-01, HLR-GEN-02, HLR-GEN-03, HLR-COMM-02, HLR-EPS-04 |
| [0017](0017-shared-i2c-bus-lease-to-aocs.md) | The shared I²C bus is lent to the AOCS ESP32 for a bounded time; the INA219 is not read meanwhile | **Proposed** | HLR-SW-01, HLR-COMM-02, HLR-EPS-04 (deviation), HLR-GEN-03 |
| [0018](0018-esp32-ground-station-firmware.md) | The ESP32 ground station runs the bench ground's console, and speaks its language over USB serial | **Proposed** | HLR-COMM-01, HLR-COMM-03, HLR-SW-02, HLR-ADS-08 |
| [0019](0019-ground-route-pair-fusion.md) | Ground route-pair analysis and phase-aware fusion | Proposed | HLR-ADS-04 |
| [0020](0020-time-gated-adsb-startup.md) | Require a ground time anchor before ADS-B mission startup | Proposed | HLR-ADS-07, HLR-ADS-08, HLR-SW-02 |
| [0021](0021-live-ground-adsb-ingestion.md) | Feed the aircraft estimators from the ground's existing event source | Proposed | HLR-ADS-04, HLR-ADS-07, HLR-ADS-08 |
| [0022](0022-kinematic-aircraft-class-and-climb-back.md) | The ground infers a large aircraft from its kinematics, and the take-off distance from its climb | **Proposed** | rules 4.4.1, HLR-ADS-04 |
| [0023](0023-onboard-emitter-category-from-avr.md) | The satellite reads the emitter category from dump1090-fa's raw output and sends it in two spare bits of the track record | **Proposed** | rules 4.4.1, HLR-ADS-02, HLR-ADS-08 |
| [0024](0024-ground-battery-charge-estimate.md) | The ground estimates the battery's charge, autonomy and charging from the housekeeping | **Proposed** | HLR-EPS-04, REG-09 |
| [0026](0026-heaters-by-telecommand.md) | The battery heaters go on and off by telecommand only; their state in the housekeeping | **Proposed**; supersedes D4's thermostat | HLR-EPS-04, HLR-COMM-02 |
