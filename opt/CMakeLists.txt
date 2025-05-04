set(SOURCE_FILES
	ConstantBranch.cpp
	ConstantOps.cpp
	DeadBlocks.cpp
	LICM.cpp
	Passes.cpp
	RegAlloc.cpp
	SSABuilder.cpp
)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fno-rtti")

# Don't change this
add_library(opt ${SOURCE_FILES})
