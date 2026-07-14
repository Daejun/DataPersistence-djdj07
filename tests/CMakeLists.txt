FetchContent_Declare(
    catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.5.4
)
FetchContent_MakeAvailable(catch2)

list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)

add_executable(json_crud_tests
    test_json_path.cpp
    test_crud.cpp
    test_search.cpp
    test_schema_validator.cpp
    test_backup.cpp
)
target_link_libraries(json_crud_tests PRIVATE json_crud_core Catch2::Catch2WithMain)

include(CTest)
include(Catch)
catch_discover_tests(json_crud_tests)
