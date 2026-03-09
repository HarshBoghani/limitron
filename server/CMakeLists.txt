cmake_minimum_required(VERSION 3.15)
project(RateLimiter VERSION 1.0 LANGUAGES CXX)

# C++ settings
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Try to find Protobuf and gRPC (via vcpkg or system install)
find_package(Protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(REDISPP REQUIRED redis++)
message(STATUS "REDISPP include dirs: ${REDISPP_INCLUDE_DIRS}")
message(STATUS "REDISPP library dirs: ${REDISPP_LIBRARY_DIRS}")
message(STATUS "REDISPP libraries: ${REDISPP_LIBRARIES}")
message(STATUS "Found redis++ via pkg-config: includes=${REDISPP_INCLUDE_DIRS}")
message(STATUS "Found Protobuf ${Protobuf_VERSION}")
message(STATUS "Found gRPC     ${gRPC_VERSION}")

# ---------------------------------------------------------------------
# Proto generation setup
# ---------------------------------------------------------------------
set(PROTO_DIR proto)
set(PROTO_FILE  ${PROTO_DIR}/limiter.proto)
if (NOT EXISTS ${PROTO_FILE})
    message(FATAL_ERROR "Proto file not found: ${PROTO_FILE}")
endif()

# Where generated files will live
set(GEN_DIR     ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${GEN_DIR})

# derive proto base name
get_filename_component(PROTO_FILENAME ${PROTO_FILE} NAME_WE)

# full generated paths
set(GENERATED_PB_CC   ${GEN_DIR}/${PROTO_FILENAME}.pb.cc)
set(GENERATED_PB_H    ${GEN_DIR}/${PROTO_FILENAME}.pb.h)
set(GENERATED_GRPC_CC ${GEN_DIR}/${PROTO_FILENAME}.grpc.pb.cc)
set(GENERATED_GRPC_H  ${GEN_DIR}/${PROTO_FILENAME}.grpc.pb.h)

# Custom command: invoke protoc to generate both protobuf and grpc C++ sources
add_custom_command(
        OUTPUT ${GENERATED_PB_CC} ${GENERATED_PB_H} ${GENERATED_GRPC_CC} ${GENERATED_GRPC_H}
        COMMAND $<TARGET_FILE:protobuf::protoc>
        --proto_path=${PROTO_DIR}
        --cpp_out=${GEN_DIR}
        --grpc_out=${GEN_DIR}
        --plugin=protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>
        ${PROTO_FILE}
        DEPENDS ${PROTO_FILE} $<TARGET_FILE:gRPC::grpc_cpp_plugin> $<TARGET_FILE:protobuf::protoc>
        COMMENT "Generating C++ protobuf and gRPC sources from ${PROTO_FILE}"
        VERBATIM
)

# ---------------------------------------------------------------------
# Library for generated code
# ---------------------------------------------------------------------
add_library(limiter_proto STATIC
        ${GENERATED_PB_CC}
        ${GENERATED_GRPC_CC}
        ${GENERATED_PB_H}
        ${GENERATED_GRPC_H}
)

# Make sure build knows where to find generated headers
target_include_directories(limiter_proto PUBLIC ${GEN_DIR})

# Link against protobuf and gRPC (these are PUBLIC so users of limiter_proto inherit them)
target_link_libraries(limiter_proto PUBLIC
        protobuf::libprotobuf
        gRPC::grpc++
)

# Ensure generated files are built before the limiter_proto target is used
add_dependencies(limiter_proto protobuf::libprotobuf gRPC::grpc++)

# ---------------------------------------------------------------------
# Rate limiter core library
# ---------------------------------------------------------------------
add_library(ratelimiter_lib src/RateLimiter.cpp)
target_include_directories(ratelimiter_lib PUBLIC
        src
)

# ---------------------------------------------------------------------
# Small test / phase-1 app
# ---------------------------------------------------------------------
add_executable(rate_limiter_app src/main.cpp)
target_link_libraries(rate_limiter_app PRIVATE
        ratelimiter_lib
)

# ---------------------------------------------------------------------
# gRPC server executable
# ---------------------------------------------------------------------
add_executable(rate_limiter_server src/server.cpp)
# make sure server sees headers & link dirs provided by pkg-config
target_include_directories(rate_limiter_server PRIVATE ${REDISPP_INCLUDE_DIRS})
target_compile_options(rate_limiter_server PRIVATE ${REDISPP_CFLAGS_OTHER})

# add library search paths so -lredis++ and -lhiredis can be resolved
# (requires CMake >= 3.13; if you have an older CMake use link_directories instead)
target_link_directories(rate_limiter_server PRIVATE ${REDISPP_LIBRARY_DIRS})

target_link_libraries(rate_limiter_server PRIVATE
        limiter_proto
        ratelimiter_lib
        gRPC::grpc++
        protobuf::libprotobuf
        ${REDISPP_LIBRARIES}
)


# (optional) gRPC reflection if available and you want it:
if (TARGET gRPC::grpc++_reflection)
    target_link_libraries(rate_limiter_server PRIVATE gRPC::grpc++_reflection)
endif()

# ---------------------------------------------------------------------
# gRPC client executable (if you have a client)
# ---------------------------------------------------------------------
if (EXISTS "src/Client.cpp")
    add_executable(rate_limiter_client src/Client.cpp)
    target_link_libraries(rate_limiter_client PRIVATE
            limiter_proto
            protobuf::libprotobuf
            gRPC::grpc++
    )
endif()

# ---------------------------------------------------------------------
# Misc - install dev-friendly target for IDEs
# ---------------------------------------------------------------------
# Allow IDEs to see the generated files
set_property(DIRECTORY APPEND PROPERTY ADDITIONAL_MAKE_CLEAN_FILES ${GEN_DIR})
