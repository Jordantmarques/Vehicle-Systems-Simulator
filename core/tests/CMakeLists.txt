# Unit tests (ctest). Built only with VSS_TEST_COMPONENTS=ON.
set(VSS_DATA_PARAMS ${PROJECT_SOURCE_DIR}/data/BNR34.engine.params.json)

function(vss_test name)
  add_executable(${name} ${name}.cpp)
  target_link_libraries(${name} PRIVATE vss_core)
  target_compile_definitions(${name} PRIVATE
    VSS_DATA_PARAMS="${VSS_DATA_PARAMS}"
    VSS_TESTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    VSS_BINARY_TESTS_DIR="${CMAKE_CURRENT_BINARY_DIR}")
  add_test(NAME ${name} COMMAND ${name})
endfunction()

vss_test(test_kinematics)
vss_test(test_pedals)
vss_test(test_sim)
vss_test(test_timecontrol)
vss_test(test_replay)
vss_test(test_package)
vss_test(test_event_ties)
# I1b: BNR34 mean-value engine, controllers, integrated model, Sim wiring.
vss_test(test_mv_engine)
vss_test(test_mv_model)
vss_test(test_controllers)
vss_test(test_bnr34)
# I2-1a: load-time state check (C2.26) and hook 18, endpoint tests.
vss_test(test_state_check)

# V-12 c(i): same packages, shipped-equivalent core (VSS_TEST_COMPONENTS=OFF).
add_executable(test_package_notest test_package_notest.cpp)
target_link_libraries(test_package_notest PRIVATE vss_core_notest)
target_compile_definitions(test_package_notest PRIVATE
  VSS_DATA_PARAMS="${VSS_DATA_PARAMS}"
  VSS_TESTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
  VSS_BINARY_TESTS_DIR="${CMAKE_CURRENT_BINARY_DIR}")
add_test(NAME test_package_notest COMMAND test_package_notest)

# CLI smoke tests (vss_cli run -> record -> replay; describe; refusal exit codes).
set(VSS_CLI_OUT "${CMAKE_CURRENT_BINARY_DIR}/cli_out")
add_test(NAME cli_run_tap_hold COMMAND vss_cli run --scenario "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/tap_hold.json"
         --out "${VSS_CLI_OUT}/tap" --hash-every 1 --record "${VSS_CLI_OUT}/tap.replay.jsonl")
# I1b constraint (C2.15 §7): the I1a scenario still reproduces its I1a layout-1 hash (IN-TAP-HOLD, 10 s).
set_tests_properties(cli_run_tap_hold PROPERTIES FIXTURES_SETUP cli_tap
                     PASS_REGULAR_EXPRESSION "ran 10000 ticks, final H 9cab9245ef3e0332 \\(layout 1\\)")
add_test(NAME cli_replay_tap_hold COMMAND vss_cli replay --package "${CMAKE_CURRENT_SOURCE_DIR}/packages/prescribed"
         --replay "${VSS_CLI_OUT}/tap.replay.jsonl")
set_tests_properties(cli_replay_tap_hold PROPERTIES FIXTURES_REQUIRED cli_tap PASS_REGULAR_EXPRESSION "\"mismatches\": 0")
add_test(NAME cli_run_step_cycle COMMAND vss_cli run --scenario "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/step_cycle.json"
         --out "${VSS_CLI_OUT}/step")
add_test(NAME cli_describe COMMAND vss_cli --describe --package "${CMAKE_CURRENT_SOURCE_DIR}/packages/prescribed" --n-sub 16)
set_tests_properties(cli_describe PROPERTIES PASS_REGULAR_EXPRESSION "\"n_sub\": 16")
add_test(NAME cli_refuses_dup_writer COMMAND vss_cli --describe --package "${CMAKE_CURRENT_SOURCE_DIR}/packages/dup_writer")
set_tests_properties(cli_refuses_dup_writer PROPERTIES WILL_FAIL TRUE)
# I1b negative packages (ADR-001 §2, §4; V-14 d): refused by the CLI loader too.
foreach(neg two_speed_sources no_speed_source declared_mismatch fault_writer dyno_without_mv)
  add_test(NAME cli_refuses_${neg} COMMAND vss_cli --describe --package "${CMAKE_CURRENT_SOURCE_DIR}/packages/${neg}")
  set_tests_properties(cli_refuses_${neg} PROPERTIES WILL_FAIL TRUE)
endforeach()
# I1b describe: lambda_max and hash_layout for both packages.
add_test(NAME cli_describe_prescribed_lambda COMMAND vss_cli --describe --package "${CMAKE_CURRENT_SOURCE_DIR}/packages/prescribed")
set_tests_properties(cli_describe_prescribed_lambda PROPERTIES PASS_REGULAR_EXPRESSION "\"hash_layout\": 1,.*\"lambda_max\": 5\\.0")
set(VSS_BNR34 "${PROJECT_SOURCE_DIR}/packages/bnr34_vspec2_2000")
add_test(NAME cli_describe_bnr34 COMMAND vss_cli --describe --package "${VSS_BNR34}")
set_tests_properties(cli_describe_bnr34 PROPERTIES PASS_REGULAR_EXPRESSION "\"hash_layout\": 2,.*\"lambda_max\": 7325\\.4")
# Event ring smaller than the run: events.jsonl still holds the full log (5853 records for IN-TAP-HOLD 10 s).
add_test(NAME cli_run_small_ring COMMAND vss_cli run --scenario "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/tap_hold.json"
         --out "${VSS_CLI_OUT}/ring" --event-capacity 100)
set_tests_properties(cli_run_small_ring PROPERTIES PASS_REGULAR_EXPRESSION "5853 events")
set_tests_properties(cli_run_step_cycle PROPERTIES FIXTURES_SETUP cli_step)

# R6 M3: replay with outputs, headless and through TimeControl on a synthetic clock.
set(VSS_PKG "${CMAKE_CURRENT_SOURCE_DIR}/packages/prescribed")
set(VSS_TAP_REPLAY "${VSS_CLI_OUT}/tap.replay.jsonl")
function(vss_cli_replay name)
  add_test(NAME cli_${name} COMMAND vss_cli replay --package "${VSS_PKG}" --replay "${VSS_TAP_REPLAY}"
           --out "${VSS_CLI_OUT}/${name}" --hash-every 1 ${ARGN})
  set_tests_properties(cli_${name} PROPERTIES FIXTURES_REQUIRED cli_tap FIXTURES_SETUP cli_replays)
endfunction()
vss_cli_replay(replay_headless)
vss_cli_replay(replay_60fps --fps 60)
vss_cli_replay(replay_144fps --fps 144)
vss_cli_replay(replay_uncapped --uncapped)
vss_cli_replay(replay_jitter_r01 --jitter-ms 5,50 --jitter-seed 7 --rate 0.1)

# R6 L1: a recording with no hash record (50 ticks < 100) must not pass replay.
add_test(NAME cli_run_short COMMAND vss_cli run --scenario "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/short.json"
         --out "${VSS_CLI_OUT}/short" --record "${VSS_CLI_OUT}/short.replay.jsonl")
set_tests_properties(cli_run_short PROPERTIES FIXTURES_SETUP cli_short)
add_test(NAME cli_replay_no_hashes_fails COMMAND vss_cli replay --package "${VSS_PKG}" --replay "${VSS_CLI_OUT}/short.replay.jsonl")
set_tests_properties(cli_replay_no_hashes_fails PROPERTIES FIXTURES_REQUIRED cli_short WILL_FAIL TRUE)

# R6 L6: --dt 0 refused.
add_test(NAME cli_refuses_dt_zero COMMAND vss_cli run --scenario "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/short.json"
         --out "${VSS_CLI_OUT}/dt0" --dt 0)
set_tests_properties(cli_refuses_dt_zero PROPERTIES WILL_FAIL TRUE)

# Output checks for the step cycle and the replays (R6 L5, M3).
vss_test(test_cli_outputs)
set_tests_properties(test_cli_outputs PROPERTIES FIXTURES_REQUIRED "cli_step;cli_replays;cli_tap")

# run --record-hash-every 1: the recording carries H for every tick and replay checks all 10,000.
add_test(NAME cli_run_record_every1 COMMAND vss_cli run --scenario "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/tap_hold.json"
         --out "${VSS_CLI_OUT}/tap_every1" --record "${VSS_CLI_OUT}/tap_every1.replay.jsonl" --record-hash-every 1)
set_tests_properties(cli_run_record_every1 PROPERTIES FIXTURES_SETUP cli_every1)
add_test(NAME cli_replay_record_every1 COMMAND vss_cli replay --package "${VSS_PKG}" --replay "${VSS_CLI_OUT}/tap_every1.replay.jsonl" --fps 60)
set_tests_properties(cli_replay_record_every1 PROPERTIES FIXTURES_REQUIRED cli_every1
                     PASS_REGULAR_EXPRESSION "\"hashes_checked\": 10000")

# I1b: BNR34 through the CLI (layout 2): run -> record -> replay headless and through TimeControl; hook 16 fault
# injection with its fault record, replayed; the idle_warm generation scenario is reproducible.
add_test(NAME cli_run_bnr34_dyno COMMAND vss_cli run --scenario "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/bnr34_dyno.json"
         --out "${VSS_CLI_OUT}/bnr34" --hash-every 1 --record "${VSS_CLI_OUT}/bnr34.replay.jsonl" --record-hash-every 1)
set_tests_properties(cli_run_bnr34_dyno PROPERTIES FIXTURES_SETUP cli_bnr34 PASS_REGULAR_EXPRESSION "ran 8000 ticks, final H [0-9a-f]+ \\(layout 2\\)")
add_test(NAME cli_replay_bnr34_headless COMMAND vss_cli replay --package "${VSS_BNR34}" --replay "${VSS_CLI_OUT}/bnr34.replay.jsonl")
set_tests_properties(cli_replay_bnr34_headless PROPERTIES FIXTURES_REQUIRED cli_bnr34 PASS_REGULAR_EXPRESSION "\"hashes_checked\": 8000,.*\"mismatches\": 0")
add_test(NAME cli_replay_bnr34_jitter COMMAND vss_cli replay --package "${VSS_BNR34}" --replay "${VSS_CLI_OUT}/bnr34.replay.jsonl"
         --jitter-ms 5,50 --jitter-seed 3 --rate 0.25)
set_tests_properties(cli_replay_bnr34_jitter PROPERTIES FIXTURES_REQUIRED cli_bnr34 PASS_REGULAR_EXPRESSION "\"hashes_checked\": 8000,.*\"mismatches\": 0")
add_test(NAME cli_run_bnr34_inject_fault COMMAND vss_cli run --scenario "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/bnr34_dyno.json"
         --out "${VSS_CLI_OUT}/bnr34_fault" --record "${VSS_CLI_OUT}/bnr34_fault.replay.jsonl" --inject-fault 1234:overspeed)
set_tests_properties(cli_run_bnr34_inject_fault PROPERTIES FIXTURES_SETUP cli_bnr34_fault
                     PASS_REGULAR_EXPRESSION "halted: fault overspeed at tick 1234")
add_test(NAME cli_replay_bnr34_fault COMMAND vss_cli replay --package "${VSS_BNR34}" --replay "${VSS_CLI_OUT}/bnr34_fault.replay.jsonl" --fps 60)
set_tests_properties(cli_replay_bnr34_fault PROPERTIES FIXTURES_REQUIRED cli_bnr34_fault
                     PASS_REGULAR_EXPRESSION "\"fault\": \\{[^}]*\"tick\": 1234.*\"mismatches\": 0")
add_test(NAME cli_idle_warm_reproducible COMMAND vss_cli run --scenario "${VSS_BNR34}/scenarios/idle_warm.json"
         --out "${VSS_CLI_OUT}/idle_warm_gen" --save-state "${VSS_CLI_OUT}/idle_warm.json" --state-id idle_warm
         --state-description "idle_warm (engineering rev 7, 4.6): engine_off, ignition start 0-1.5 s, then run, pedals released, no dyno load, 21.5 s (scenarios/idle_warm.json). Provenance and steady check: idle_warm.json.provenance.json.")
set_tests_properties(cli_idle_warm_reproducible PROPERTIES FIXTURES_SETUP cli_idle_warm)
add_test(NAME cli_idle_warm_matches_package COMMAND ${CMAKE_COMMAND} -E compare_files
         "${VSS_CLI_OUT}/idle_warm.json" "${VSS_BNR34}/states/idle_warm.json")
set_tests_properties(cli_idle_warm_matches_package PROPERTIES FIXTURES_REQUIRED cli_idle_warm)
# I2-1a (C2.26, hook 18): vss_cli run --state-file loads through load_snapshot (load-time state check, refusal exit 2);
# --load-unchecked (test builds only) routes it through hook 18, so the M-1 prescribed state loads and tick 0 faults (exit 7).
set(VSS_C226_STATE "${CMAKE_CURRENT_SOURCE_DIR}/states/c226_prescribed_overspeed.json")
add_test(NAME cli_state_file_refused COMMAND vss_cli run --scenario "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/tap_hold.json"
         --out "${VSS_CLI_OUT}/c226_refused" --state-file "${VSS_C226_STATE}")
set_tests_properties(cli_state_file_refused PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli_state_file_refused_msg COMMAND vss_cli run --scenario "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/tap_hold.json"
         --out "${VSS_CLI_OUT}/c226_refused" --state-file "${VSS_C226_STATE}")
set_tests_properties(cli_state_file_refused_msg PROPERTIES
                     PASS_REGULAR_EXPRESSION "load-time state check \\(C2\\.26\\): omega = 942\\.52779607693799 rad/s is above the overspeed limit")
add_test(NAME cli_load_unchecked COMMAND vss_cli run --scenario "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/tap_hold.json"
         --out "${VSS_CLI_OUT}/c226_unchecked" --state-file "${VSS_C226_STATE}" --load-unchecked)
set_tests_properties(cli_load_unchecked PROPERTIES PASS_REGULAR_EXPRESSION "halted: fault overspeed at tick 0")
add_test(NAME cli_state_file_tap_hold COMMAND vss_cli run --scenario "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/tap_hold.json"
         --out "${VSS_CLI_OUT}/c226_tap" --state-file "${CMAKE_CURRENT_SOURCE_DIR}/packages/prescribed/states/prescribed.json")
set_tests_properties(cli_state_file_tap_hold PROPERTIES PASS_REGULAR_EXPRESSION "ran 10000 ticks, final H 9cab9245ef3e0332 \\(layout 1\\)")
