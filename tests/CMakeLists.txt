FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.15.2
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(json_crud_tests
    test_json_path.cpp
    test_crud.cpp
    test_search.cpp
    test_schema_validator.cpp
    test_backup.cpp
    test_history.cpp
    test_command_processor.cpp
)
target_link_libraries(json_crud_tests PRIVATE json_crud_core GTest::gtest_main)

include(CTest)
include(GoogleTest)
gtest_discover_tests(json_crud_tests)
