# Require CMAKE 3.20 or higher
cmake_minimum_required(VERSION 3.20)

# Project name
project(uscc)

# Build for C++20 if we can
set(CMAKE_CXX_STANDARD 20)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Woverloaded-virtual\
 -Wcast-qual -Wno-deprecated-register -Wno-deprecated-declarations")

if(NOT DEFINED USCC_LLVM_LIB_DIR)
	set(USCC_LLVM_LIB_DIR "../../swift-project/build/Ninja-Debug/llvm-macosx-arm64/lib")
endif()

if(NOT DEFINED USCC_LLVM_INCLUDE_DIR)
	set(USCC_LLVM_INCLUDE_DIR "../../swift-project/llvm-project/llvm/include")
endif()

if(NOT DEFINED USCC_LLVM_CONFIG_INCLUDE_DIR)
	set(USCC_LLVM_CONFIG_INCLUDE_DIR "../../swift-project/build/Ninja-Debug/llvm-macosx-arm64/include")
endif()

if(APPLE)
	execute_process(COMMAND brew --prefix OUTPUT_VARIABLE BREW_PREFIX_DIR OUTPUT_STRIP_TRAILING_WHITESPACE)
	set(USCC_BREW_LIB_DIR "${BREW_PREFIX_DIR}/lib")
endif()

link_directories(${USCC_LLVM_LIB_DIR} ${USCC_BREW_LIB_DIR})
include_directories(${USCC_LLVM_INCLUDE_DIR} ${USCC_LLVM_CONFIG_INCLUDE_DIR})

# Subdirectories to build
add_subdirectory(parse)
add_subdirectory(opt)
add_subdirectory(uscc)
