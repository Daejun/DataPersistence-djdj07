add_library(json_crud_core
    JsonPath.cpp
    JsonDocument.cpp
    Crud.cpp
    Search.cpp
    SchemaValidator.cpp
    History.cpp
    Backup.cpp
    CommandProcessor.cpp
    CommandDispatcher.cpp
    Repl.cpp
)

target_include_directories(json_crud_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(json_crud_core PUBLIC nlohmann_json::nlohmann_json)
target_compile_features(json_crud_core PUBLIC cxx_std_17)

add_executable(json_crud main.cpp)
target_link_libraries(json_crud PRIVATE json_crud_core)
