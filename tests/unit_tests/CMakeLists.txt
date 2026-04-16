include(GoogleTest)

add_executable(fdk-aac_unit_tests
  fake_smoke_test.cpp
  test_FDK_audio.cpp
  test_FDK_core.cpp
  test_FDK_delay.cpp
  test_aacdec_hcr_bit.cpp
  test_abs.cpp
  test_autocorr2nd.cpp
  test_channelinfo.cpp
  test_fixminmax.cpp
  test_huff_dec.cpp
  test_interface.cpp
  test_pre_echo_control.cpp
  test_rvlcbit.cpp
  test_sacenc_vectorfunctions.cpp
  test_sacenc_paramextract.cpp
  test_scale_arm.cpp
  test_scramble.cpp
  test_spreading.cpp
  test_tpdec_drm.cpp
  test_usacdec_lpd.cpp)

target_link_libraries(fdk-aac_unit_tests
  PRIVATE
    fdk-aac
    gtest_main)

target_include_directories(fdk-aac_unit_tests
  PRIVATE
    ${CMAKE_SOURCE_DIR}/libAACdec/src
    ${CMAKE_SOURCE_DIR}/libAACenc/src
    ${CMAKE_SOURCE_DIR}/libArithCoding/include
    ${CMAKE_SOURCE_DIR}/libDRCdec/include
    ${CMAKE_SOURCE_DIR}/libSACdec/include
    ${CMAKE_SOURCE_DIR}/libSACenc/include
    ${CMAKE_SOURCE_DIR}/libSACenc/src
    ${CMAKE_SOURCE_DIR}/libSBRdec/include
    ${CMAKE_SOURCE_DIR}/libSBRdec/src
    ${CMAKE_SOURCE_DIR}/libSBRenc/include
    ${CMAKE_SOURCE_DIR}/libMpegTPDec/include
    ${CMAKE_SOURCE_DIR}/libMpegTPDec/src
    ${CMAKE_SOURCE_DIR}/libMpegTPEnc/include
    ${CMAKE_SOURCE_DIR}/libFDK/include
    ${CMAKE_SOURCE_DIR}/libPCMutils/include)

gtest_discover_tests(fdk-aac_unit_tests)
