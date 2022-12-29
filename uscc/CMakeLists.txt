set(SOURCE_FILES
	main.cpp
)

set(USCC_LIBRARIES
	curses
	dl
	pthread
	zstd
	z
	LLVMipo
	LLVMVectorize
	LLVMBitWriter
	LLVMIRReader
	LLVMAsmParser
	LLVMTableGen
	LLVMOption
	LLVMX86AsmParser
	LLVMX86CodeGen
	LLVMX86Desc
	LLVMX86Disassembler
	LLVMX86Info
	LLVMX86TargetMCA
	LLVMAArch64AsmParser
	LLVMAArch64CodeGen
	LLVMAArch64Desc
	LLVMAArch64Disassembler
	LLVMAArch64Info
	LLVMAArch64Utils
	LLVMAsmParser
	LLVMAsmPrinter
	LLVMSelectionDAG
	LLVMAsmPrinter
	LLVMLineEditor
	LLVMMCA
	LLVMMCDisassembler
	LLVMInstrumentation
	LLVMInterpreter
	LLVMCodeGen
	LLVMScalarOpts
	LLVMInstCombine
	LLVMTransformUtils
	LLVMAnalysis
	LLVMProfileData
	LLVMMCJIT
	LLVMTarget
	LLVMRuntimeDyld
	LLVMObject
	LLVMMCParser
	LLVMBitReader
	LLVMExecutionEngine
	LLVMMC
	LLVMCore
	LLVMSupport
	LLVMGlobalISel
	LLVMDebugInfoDWARF
	LLVMBinaryFormat
	LLVMBitstreamReader
	LLVMDemangle
	LLVMCFGuard
	LLVMTextAPI
	LLVMRemarks
	LLVMDebugInfoCodeView
)


# Name of executable
add_executable(uscc ${SOURCE_FILES})

# Link main vs the source library
target_link_libraries(uscc parse opt ${USCC_LIBRARIES})
