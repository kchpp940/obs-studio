project(obs-cmocka)

find_package(CMocka CONFIG REQUIRED)

# Serializer test
add_executable(test_serializer test_serializer.c)
target_include_directories(test_serializer PRIVATE ${CMOCKA_INCLUDE_DIR})
target_link_libraries(test_serializer PRIVATE OBS::libobs ${CMOCKA_LIBRARIES})
add_test(test_serializer ${CMAKE_CURRENT_BINARY_DIR}/test_serializer)

# darray test
add_executable(test_darray test_darray.c)
target_include_directories(test_darray PRIVATE ${CMOCKA_INCLUDE_DIR})
target_link_libraries(test_darray PRIVATE OBS::libobs ${CMOCKA_LIBRARIES})

add_test(test_darray ${CMAKE_CURRENT_BINARY_DIR}/test_darray)

# bitstream test
add_executable(test_bitstream test_bitstream.c)
target_include_directories(test_bitstream PRIVATE ${CMOCKA_INCLUDE_DIR})
target_link_libraries(test_bitstream PRIVATE OBS::libobs ${CMOCKA_LIBRARIES})

add_test(test_bitstream ${CMAKE_CURRENT_BINARY_DIR}/test_bitstream)

# OS path test
add_executable(test_os_path test_os_path.c)
target_include_directories(test_os_path PRIVATE ${CMOCKA_INCLUDE_DIR})
target_link_libraries(test_os_path PRIVATE OBS::libobs ${CMOCKA_LIBRARIES})

add_test(test_os_path ${CMAKE_CURRENT_BINARY_DIR}/test_os_path)

# Output validation test
add_executable(test_output_validation test_output_validation.c)
target_include_directories(test_output_validation PRIVATE ${CMOCKA_INCLUDE_DIR})
target_link_libraries(test_output_validation PRIVATE OBS::libobs ${CMOCKA_LIBRARIES})

add_test(test_output_validation ${CMAKE_CURRENT_BINARY_DIR}/test_output_validation)

# Output pre-check validation test (NEW - contract tests for 5 entry paths)
add_executable(test_output_precheck test_output_precheck.c)
target_include_directories(test_output_precheck PRIVATE ${CMOCKA_INCLUDE_DIR})
target_link_libraries(test_output_precheck PRIVATE OBS::libobs ${CMOCKA_LIBRARIES})

add_test(test_output_precheck ${CMAKE_CURRENT_BINARY_DIR}/test_output_precheck)

# Output validation test V2 (accurate function-level inspection)
# This test verifies the exact placement of checks within specific functions
add_executable(test_output_validation_v2 test_output_validation_v2.c)
target_include_directories(test_output_validation_v2 PRIVATE ${CMOCKA_INCLUDE_DIR})
target_link_libraries(test_output_validation_v2 PRIVATE OBS::libobs ${CMOCKA_LIBRARIES})

add_test(test_output_validation_v2 ${CMAKE_CURRENT_BINARY_DIR}/test_output_validation_v2)
