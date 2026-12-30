# vss_core: headless simulation core (contract C2.7 §1, §5 I1a; I1b: BNR34 mean-value engine, C2.15-C2.20).
set(VSS_CORE_SOURCES
  src/kinematics.cpp
  src/params.cpp
  src/inputs.cpp
  src/events.cpp
  src/schema.cpp
  src/hash.cpp
  src/package.cpp
  src/sim.cpp
  src/timecontrol.cpp
  src/replay.cpp
  src/mv_engine.cpp
  src/controllers.cpp
  src/mv_model.cpp
)

# Embed the JSON schemas into the library so a package is validated without extra files.
set(VSS_SCHEMA_DIR ${CMAKE_CURRENT_SOURCE_DIR}/schema)
set(VSS_SCHEMA_CPP ${CMAKE_CURRENT_BINARY_DIR}/vss_schemas.cpp)
if(EXISTS ${VSS_SCHEMA_DIR}/vehicle.schema.json)
  file(READ ${VSS_SCHEMA_DIR}/vehicle.schema.json VSS_VEHICLE_SCHEMA)
  file(READ ${VSS_SCHEMA_DIR}/state.schema.json VSS_STATE_SCHEMA)
  configure_file(${CMAKE_CURRENT_SOURCE_DIR}/src/schemas.cpp.in ${VSS_SCHEMA_CPP} @ONLY)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    ${VSS_SCHEMA_DIR}/vehicle.schema.json ${VSS_SCHEMA_DIR}/state.schema.json ${CMAKE_CURRENT_SOURCE_DIR}/src/schemas.cpp.in)
  list(APPEND VSS_CORE_SOURCES ${VSS_SCHEMA_CPP})
endif()

# Builds one variant of the core. test_components = ON allows @0 test types from core/tests packages.
function(vss_add_core name test_components)
  add_library(${name} STATIC ${VSS_CORE_SOURCES})
  target_include_directories(${name} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/third_party)
  if(test_components)
    target_compile_definitions(${name} PUBLIC VSS_TEST_COMPONENTS=1
      VSS_TEST_PACKAGE_ROOT="${PROJECT_SOURCE_DIR}/core/tests")
  else()
    target_compile_definitions(${name} PUBLIC VSS_TEST_COMPONENTS=0)
  endif()
  target_compile_definitions(${name} PUBLIC
    VSS_CORE_VERSION="${PROJECT_VERSION}"
    VSS_BUILD_TYPE="$<CONFIG>")
endfunction()

vss_add_core(vss_core ${VSS_TEST_COMPONENTS})
if(VSS_TEST_COMPONENTS)
  # Shipping-equivalent variant, used only to test that @0 types are refused (V-12 c(i)).
  vss_add_core(vss_core_notest OFF)
endif()
