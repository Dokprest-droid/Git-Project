cmake_minimum_required(VERSION 3.16)
project(MyGit LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(mygit main.cpp
    algorithms/Hasher.cpp
    storage/FileManager.cpp storage/RepositoryStorage.cpp
    service/RepositoryService.cpp service/WorkspaceService.cpp
    service/CommitService.cpp service/HistoryService.cpp
    service/MergeService.cpp service/RemoteService.cpp)

if(WIN32)
    target_compile_definitions(mygit PRIVATE _WIN32_WINNT=0x0A00)
    target_link_libraries(mygit PRIVATE bcrypt)
else()
    find_package(OpenSSL REQUIRED)
    target_link_libraries(mygit PRIVATE OpenSSL::Crypto)
endif()

enable_testing()
add_executable(structures_test tests/structures.cpp)
add_test(NAME structures COMMAND structures_test)

find_package(Python3 3.8 QUIET COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME cli COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli.py" "$<TARGET_FILE:mygit>" -v)
endif()
