cmake_minimum_required(VERSION 3.15)
project(AbstractInterpreter CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")

# Find Flex and Bison
find_package(BISON REQUIRED)
find_package(FLEX REQUIRED)

# Generate parser and lexer
BISON_TARGET(WhileParser 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/parser/while.y 
    ${CMAKE_CURRENT_BINARY_DIR}/while.tab.cpp
    DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/while.tab.h
)

FLEX_TARGET(WhileLexer 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/parser/while.l 
    ${CMAKE_CURRENT_BINARY_DIR}/lex.yy.cpp
)

ADD_FLEX_BISON_DEPENDENCY(WhileLexer WhileParser)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${CMAKE_CURRENT_BINARY_DIR})

# Source files
set(SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ast.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ast_printer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/cfg/cfg.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/domains/interval.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/domains/abstract_state.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/solver/solver.cpp
    ${BISON_WhileParser_OUTPUTS}
    ${FLEX_WhileLexer_OUTPUTS}
)

# Executable
add_executable(ai ${SOURCES})

# Copy test files
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/tests 
     DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
