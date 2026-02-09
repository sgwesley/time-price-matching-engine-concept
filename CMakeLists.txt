cmake_minimum_required(VERSION 3.14)
project(time-price-matching-engine-concept CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    asio
    GIT_REPOSITORY https://github.com/chriskohlhoff/asio.git
    GIT_TAG asio-1-36-0 # latest
)

FetchContent_MakeAvailable(asio)

FetchContent_Declare(
  readerwriterqueue
  GIT_REPOSITORY https://github.com/cameron314/readerwriterqueue.git
  GIT_TAG master
)

FetchContent_MakeAvailable(readerwriterqueue)

option(BUILD_TESTS "Build tests" ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_executable(app
  src/main.cpp
  src/order_book.cpp
  src/controller.cpp
  src/udp_receiver.cpp
  src/publisher.cpp
)

target_include_directories(app 
  PUBLIC
    ${CMAKE_SOURCE_DIR}/include
    ${readerwriterqueue_SOURCE_DIR}
    ${asio_SOURCE_DIR}/asio/include
  )

target_link_libraries(app
  PRIVATE
    pthread
)

target_compile_definitions(app
    PRIVATE
        ASIO_STANDALONE
)


if(BUILD_TESTS)
  find_package(GTest REQUIRED)

  enable_testing()

  add_executable(run_tests
    tests/test_message_parser.cpp 
    tests/test_controller_publish.cpp
    src/controller.cpp
    src/order_book.cpp
  )
  target_link_libraries(run_tests GTest::gtest_main)

  include(GoogleTest)
  gtest_discover_tests(run_tests)
endif()
