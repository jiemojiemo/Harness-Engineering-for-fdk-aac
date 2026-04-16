include(GoogleTest)

add_executable(fdk-aac_unit_tests
  fake_smoke_test.cpp)

target_link_libraries(fdk-aac_unit_tests
  PRIVATE
    fdk-aac
    gtest_main)

gtest_discover_tests(fdk-aac_unit_tests)
