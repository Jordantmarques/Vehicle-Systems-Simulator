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
set_tests_properties(cli_run_tap_hold PROPERTIES FIXTURES_SETUP cli_tap PASS_REGULAR_EXPRESSION "ran 10000 ticks")
add_test(NAME cli_replay_tap_hold COMMAND vss_cli replay --package "${CMAKE_CURRENT_SOURCE_DIR}/packages/prescribed"
         --replay "${VSS_CLI_OUT}/tap.replay.jsonl")
set_tests_properties(cli_replay_tap_hold PROPERTIES FIXTURES_REQUIRED cli_tap PASS_REGULAR_EXPRESSION "\"mismatches\": 0")
add_test(NAME cli_run_step_cycle COMMAND vss_cli run --scenario "${CMAKE_CURRENT_SOURCE_DIR}/scenarios/step_cycle.json"
         --out "${VSS_CLI_OUT}/step")
add_test(NAME cli_describe COMMAND vss_cli --describe --package "${CMAKE_CURRENT_SOURCE_DIR}/packages/prescribed" --n-sub 16)
set_tests_properties(cli_describe PROPERTIES PASS_REGULAR_EXPRESSION "\"n_sub\": 16")
add_test(NAME cli_refuses_dup_writer COMMAND vss_cli --describe --package "${CMAKE_CURRENT_SOURCE_DIR}/packages/dup_writer")
set_tests_properties(cli_refuses_dup_writer PROPERTIES WILL_FAIL TRUE)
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
