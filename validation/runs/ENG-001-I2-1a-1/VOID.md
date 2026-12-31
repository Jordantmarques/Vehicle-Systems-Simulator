# ENG-001-I2-1a-1: VOID (validation script bugs; no verdict)

- validation_engineer (vss-review), 2026-12-30. Run of `scripts/run_v14jkl.ps1` rev 1 on the snapshot of ENG-001-I2-1a (manifest 36a6e1538ba1063aab9fa4a110a22bad58b46c4a12cd1c6bdc40e205149e148f) built in `build/vi2a-src`.
- Result: 41 PASS, 49 FAIL. Every FAIL comes from the script, not the core:
  1. j3 and j5 (and the k3 copies of j5) bound an empty string to the scenario parameter by position, so vss_cli was called without `--scenario` ("run needs --scenario <file> and --out <dir>");
  2. limits were formatted with .NET's `E` exponent, the core prints `%.17g` with `e`, so the j6 value match failed although the values were equal;
  3. the package-hash check read `.run.package.hash`; run.json has `.package.hash`.
- No expected value was changed. Rerun with the fixed script as ENG-001-I2-1a-2 (C2.25). Results seen here before the rerun (disclosed): the j6 and j7 messages, k1–k4 and the x checks, which all behaved as expected.
- Log: `logs/vi2a1_run_v14jkl.log`.