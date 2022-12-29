find_package(FLEX REQUIRED)

include_directories(.)

FLEX_TARGET(SCANNER usc.l  ${CMAKE_CURRENT_BINARY_DIR}/FlexLexer.cpp COMPILE_FLAGS "-+")

set(SOURCE_FILES
	ASTEmit.cpp
	ASTExpr.cpp
	ASTNodes.cpp
	ASTPrint.cpp
	ASTStmt.cpp
	Emitter.cpp
	Parse.cpp
	ParseExcept.cpp
	ParseExpr.cpp
	ParseStmt.cpp
	Symbols.cpp
	Tokens.cpp
)

# Don't change this
add_library(parse ${SOURCE_FILES} ${FLEX_SCANNER_OUTPUTS})
