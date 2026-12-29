# Engine acceptance cases

These are planned checks. No tests have run on a vehicle simulator. Set test tolerances, fixture versions and initial conditions before recording results.

## ENG-001 | First running path

1. Start at idle in neutral. Record one 100 ms accelerator tap, a release and then a two-second partial hold. Check that both inputs register, speed remains zero, RPM responds to positive net torque and returns toward idle on release. Repeat after switching focus while holding the pedal. It must release.
2. Pause while a piston is moving. Orbit, change view and wait. Verify the state is unchanged. Advance by crank angle with engine events enabled. After 720° of crank travel, verify 360° cam travel and the same geometric phase. Thermodynamic state need not repeat.
3. Replay the recorded input at different render frame rates. Compare the same simulation ticks, including crank travel across angle wrap. Require identical event ordering on the same build and deterministic fixture. Record numerical deviations and tolerances.
4. Return from cylinder to vehicle view. Compare tick, RPM, selected vehicle and current pedal state before and after the transition. Camera navigation must never reset the solver.

## M1 | Complete engine

- Inspect all six cylinder phases, valve clearance and both turbo paths. Document the source for firing order and valve events. If provisional, keep the limitation visible.
- Compare a neutral rev and a loaded throttle step. Log shaft speed, engine torque, load, manifold pressure and turbo shaft speeds. Confirm the response follows modeled load and air flow.
- On a steady-state full-load engine fixture, evaluate the two Nissan reference points separately. Check power in watts as torque in N·m times angular speed in rad/s. At 6,800 rpm, 206 kW corresponds to about 289.3 N·m. This conversion is a consistency check. Matching the two supplied points is calibration evidence only.
- Compare the chosen time step with half that step and report peak errors. For transient accuracy, use independent traces with known conditions or report the missing data.
