# ENG-001 I2-1a validation plan (C2.26 load-time state check, hook 18)

- Owner: validation_engineer (session vss-review), 2026-12-30. **Status: DRAFT 2** (draft 1 plus the pre-run amendments at the end, set from the I2-1a freeze facts before any I2-1a result).** Written before the I2-1a freeze and before any I2-1a code was seen. It becomes V-14 j–l in cases draft 2.16 (V-14 is the core-rules case; open question 1, R3f-L1, said its sub-case would be added "when E8 lands"; I2-1a is where it lands).
- Bindings: contract C2.26 (§ line 132); ADR-001 rev 11 §3 "State validity at load" and §9 hook 18; I2 plan rev 2 §2.1 and §10.1. Package BNR34 945f606b… (I2 binding) and the prescribed test package `core/tests/packages/prescribed`.
- Run: its own run folder `validation/runs/ENG-001-I2-1a-1/` (C2.25), scripts in `scripts/`, inputs in `inputs/` (C2.27, Use-Input), RUN.manifest. Build from a snapshot of the I2-1a freeze manifest under `build/`, test build ON and shipped build OFF.

## Method

Black-box through `vss_cli run --package <copy> --state <id>`. For each check, validation writes a package copy in the run folder's `inputs/`, identical to the bound package except one added state file, which is the bound `idle_warm` (BNR34) or the prescribed package's state with **one field changed**. Values are written with 17 significant digits; `nextafter` is .NET `[Math]::BitIncrement` / `BitDecrement` on binary64, and the written text is read back to the same bits before the run. The oracle is the limit computed from `data/` and the ADR, not the core's output.

Limits (BNR34, from data/ rev .8): ω_max = 2π·9000/60 = 942.47779607693803 rad/s (binary64, %.17g; the core's own expression order is confirmed from its message); p_floor = `plenum_pressure_floor` = 1000 Pa; A0 = `idle_bypass_area_base` = 1.87e-5, A_min = 1.0e-5, A_max = 1.2e-4 m², so I_idle ∈ [A_min − A0, A_max − A0] evaluated in binary64 as the core states it (the bound is recomputed both ways, a − b in binary64 and exactly, and any disagreement in the last bit is reported).

## Sub-cases

| Sub | Load | Expected (shipped loader, OFF and ON builds) |
|---|---|---|
| j1 | ω = ω_max exactly; ω = +0.0; ω = −0.0 | Accepted; the run starts and its first 10 ticks match a reference run from the same state written by `--save-state` (bitwise H). |
| j2 | ω = BitIncrement(ω_max) | Refused at load: exit code and message name the field ω (as the core spells it), the limit and the value at `%.17g`; no tick runs, no output trace. |
| j3 | ω = BitDecrement(−0.0) (the negative subnormal next to 0) | Refused (clamp invariant ω < 0), message as j2. |
| j4 | p_m = p_floor; p_m = BitDecrement(p_floor) | Accepted; refused (field p_m, limit 1000, value). |
| j5 | NaN, +Inf, −Inf in each carried value in turn (ω, p_m, p_b, θ frac, I_idle, pedal ramp, dyno integrator, and every other numeric field of the state) | Refused as non-finite naming that field. ω = +Inf is refused as non-finite, not as overspeed (ADR rev 11 §3). |
| j6 | I_idle = A_min − A0 and A_max − A0 exactly; BitDecrement / BitIncrement outside each | Accepted; refused naming the range (R3f-L1). |
| j7 | Several failures at once: ω = −1, p_m = 0, I_idle out of range, plus a schema error in a second file | Every failed check listed, in the order schema, layout, non-finite, ω < 0, overspeed, plenum floor, I_idle (plan §2.1; C2.21 style). |
| j8 | The shipped states `engine_off`, `idle_warm` and every test-package state | Accepted (regression). |
| k1 | Hook 18 (ON build only): the prescribed M-1 state (ω_max + 0.05 rad/s) | Shipped loader refuses it; hook 18 accepts it and the run faults by stage-only overspeed as in the freeze-4 test. |
| k2 | Hook 18: BNR34 M-1 state (ω_max − 0.465 rad/s) | Both loaders accept it; outputs identical. |
| k3 | Hook 18 with layout error, schema error, I_idle out of range; and hook 18 with ω = BitDecrement(−0.0), ω = −1, p_m below the floor and ω above the limit | Layout, schema and I_idle errors still refused. The ω < 0, overspeed and plenum-floor states are **accepted** (hook 18 skips the whole load-time state check, both kinds; lead ruling). Non-finite values: accepted by the loader as ADR rev 11 §9 states; the run then behaves as the fault guard defines (reported). |
| k5 | Black-box path | k1–k3 run through `vss_cli --load-unchecked` (test build); the OFF build refuses or does not know the flag (k4). |
| k4 | OFF build | Has no hook 18 entry point (symbol or flag absent; `vss_cli --help` and the binary checked). |
| l | I1 regression (plan §10.1) | Validation reruns the I1 CLI fixtures on its I2-1a build and compares byte-for-byte with the 0.2.0 outputs, independently of the implementer's report: tap-hold, step, ring, short, tap_every1, BNR34 D7, bnr34_fault, idle_warm_gen and the replay runs. Only listed run.json fields may differ. |

## Needs from implementation_engineer (questions for the lead)

1. **A `vss_cli` flag for hook 18 in test builds** (plan §2.1 offers one "only if validation asks"). Validation asks: k1–k3 should be run black-box, not only through the implementer's ctest. Proposed name `--load-unchecked`, test builds only.
2. **Hook 18 scope differs between the documents.** ADR rev 11 §3 and §9: hook 18 skips the load-time state check, **both kinds** (fault-guard invariants and the ω < 0 clamp invariant). Plan rev 2 §2.1: it "skips only the guard-invariant check". k3 needs to know whether ω < 0 is accepted under hook 18. The ADR is normative here; please confirm.
3. The field names in the refusal message (for example `omega` or `ω`) and the exit code for a load refusal, as fixed in the freeze.

## Lead rulings (2026-12-30)

1. `vss_cli --load-unchecked` is requested from vss-build: test builds only, absent in the OFF build. k1–k3 and k5 use it.
2. The ADR is normative: hook 18 skips the whole load-time state check, both the fault-guard invariants and the ω < 0 clamp invariant. Layout, schema and I_idle range checks still apply. Plan rev 3 is to say the same. k3 follows this.
3. Field spellings in refusal messages and the load-refusal exit code are fixed by vss-build in the I2-1a freeze notes. j2–j7 read them from there; until then the messages are matched on the field, limit and value only.

## Pre-run amendments (draft 2, 2026-12-30; set before any I2-1a result, from the freeze facts the lead relayed)

Facts (vss-build via the lead): `vss_cli run --state-file <f>` loads through load_snapshot, plus `--load-unchecked` for hook 18; a refused load exits 2, stderr "vss_cli: <message>"; prefix "state file refused by the load-time state check (C2.26): ", failures joined by "; " in check order, numbers %.17g; a non-finite field is not checked again; the OFF build parses but refuses `--load-unchecked` (exit 2; lead ruling: counts as absent for k4); JSON cannot carry NaN or ±Inf and ±1e400 is refused at parse ("406 number overflow"); ω < 0 in a file is refused first by the schema ("/omega: below minimum 0 (value …)"); hook 18 with the overspeed state gives "halted: fault overspeed at tick 0", exit 7; paths are passed relative.

Disclosed changes to expectations (none weakens a check that can be reached from a file):

- **j3 (ω just below −0.0) and every ω < 0 state:** expected refusal by the **schema** ("/omega: below minimum 0"), exit 2, not by the clamp invariant, which a file cannot reach. Under hook 18 (k3) the schema still applies (ADR: schema checks stay), so ω < 0 is **refused** there too. The plan's "hook 18 accepts ω < 0" is superseded: it is not reachable from a file; the in-memory path is covered by the implementer's ctest, which R23 reviews.
- **j5 (non-finite):** NaN and ±Inf cannot be written. j5 becomes ±1e400 in each of the 11 numeric fields of the BNR34 `idle_warm` state (dyno.integrator, dyno.ramp, dyno.setpoint, ecu.I_idle, omega, p_b, p_m, pedals.analog_applied, pedals.analog_carry, pedals.ramp, theta.frac): refused at parse, exit 2, message naming number overflow; with and without `--load-unchecked` (lead ruling). The in-memory non-finite path is ctest's (reviewed by R23, not rerun here).
- **j7 (several failures):** with non-finite and ω < 0 unreachable, j7 is overspeed + plenum floor + I_idle out of range in one state: exit 2, all three listed, in that order, joined by "; ".
- **Accepted states:** acceptance = the run starts (exit ≠ 2, no refusal text). For a state equal to a package state, the first 10 per-tick H equal the `--state <id>` run bitwise.
- **k2 (BNR34 M-1):** built black-box: an `idle_warm` run at accelerator 1.0 with `--no-limiter` for 400 ticks, saved with `--save-state`, then ω set to ω_max − 0.465 rad/s. Both loaders accept, with equal H on the first 10 ticks; what the run does afterwards is reported.
- **k4:** OFF build: `--load-unchecked` exits 2 (accepted as absent, lead ruling).
