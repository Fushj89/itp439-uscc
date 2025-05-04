//
//  Emitter.cpp
//  uscc
//
//  Implements helper classes related to LLVM IR
//  construction.
//---------------------------------------------------------
//  Portions of the code in this file are:
//  Copyright (c) 2003-2014 University of Illinois at
//  Urbana-Champaign.
//  All rights reserved.
//
//  Distributed under the University of Illinois Open Source
//  License.
//---------------------------------------------------------
//  Remaining code is:
//---------------------------------------------------------
//  Copyright (c) 2014-2022, Sanjay Madhav
//  All rights reserved.
//
//  This file is distributed under the BSD license.
//  See LICENSE.TXT for details.
//---------------------------------------------------------


#include "Emitter.h"
#include "Parse.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wconversion"
#include <llvm/IR/Value.h>
#include <llvm/IR/IRPrintingPasses.h>
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/InitializePasses.h>
#include <llvm/Bitcode/BitcodeWriterPass.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/Verifier.h>
#include <llvm/IR/DataLayout.h>
#include <llvm/IR/Dominators.h>
#include <llvm/Analysis/LoopPass.h>
#include <llvm/Support/FormattedStream.h>
#include <llvm/Support/Host.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/ToolOutputFile.h>
#include <llvm/Analysis/TargetLibraryInfo.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/Support//FileSystem.h>
#include <llvm/Support/SourceMgr.h>
#include <llvm/Support/CommandLine.h>
#include <llvm/MC/SubtargetFeature.h>
#include <llvm/IR/Module.h>
#include <llvm/CodeGen/MachineModuleInfo.h>
#include <llvm/CodeGen/CommandFlags.h>
#include <llvm/MC/MCTargetOptions.h>
#include <llvm/IRReader/IRReader.h>
#include <llvm/CodeGen/TargetPassConfig.h>
#include <llvm/CodeGen/RegAllocRegistry.h>
#include <iostream>
#include "../opt/Passes.h"
#pragma clang diagnostic pop

using namespace uscc::parse;
using namespace llvm;

extern size_t NUM_COLORS;
llvm::LLVMContext Emitter::GlobalContext;
static codegen::RegisterCodeGenFlags CGF;

CodeContext::CodeContext(StringTable& strings)
: mGlobal(Emitter::GlobalContext)
, mModule(nullptr)
, mBlock(nullptr)
, mStrings(strings)
, mPrintfIdent(nullptr)
, mPrintfType(nullptr)
, mZero(nullptr)
, mFunc(nullptr)
{
	
}

Emitter::Emitter(Parser& parser) noexcept
: mContext(parser.mStrings)
{
	if (parser.mNeedPrintf)
	{
		mContext.mPrintfIdent = parser.mSymbols.getIdentifier("printf");
	}
	
	// Initialize zero
	mContext.mZero = Constant::getNullValue(IntegerType::getInt32Ty(GlobalContext));
	
	// This is what kicks off the generation of the LLVM IR from the AST
	parser.mRoot->emitIR(mContext);
}

void Emitter::optimize() noexcept
{
	legacy::PassManager pm;
	uscc::opt::registerOptPasses(pm);
	pm.run(*mContext.mModule);
}

void Emitter::print() noexcept
{
	legacy::PassManager pm;
	pm.add(createPrintModulePass(outs()));
	pm.run(*mContext.mModule);
}

void Emitter::writeBitcode(const char* fileName) noexcept
{
	legacy::PassManager pm;
	std::error_code ec;
	raw_fd_ostream file(fileName, ec);
	pm.add(createBitcodeWriterPass(file));
	pm.run(*mContext.mModule);
}

bool Emitter::verify() noexcept
{
	return !verifyModule(*mContext.mModule, &llvm::errs());
}

// This function will take the bitcode emitted by uscc and convert it to assembly
bool Emitter::writeAsm(const char *fileName, unsigned long numColors) noexcept
{
	delete uscc::opt::createUSCCRegisterAllocator();
	// This code is copied over from llc
	InitializeNativeTarget();
	InitializeNativeTargetAsmPrinter();
	InitializeNativeTargetAsmParser();
	
	PassRegistry *Registry = PassRegistry::getPassRegistry();
	initializeCore(*Registry);
	initializeCodeGen(*Registry);
	initializeLoopStrengthReducePass(*Registry);
	initializeLowerIntrinsicsPass(*Registry);
	initializeUnreachableBlockElimLegacyPassPass(*Registry);
	
	const char* argv[] = {
		fileName,
		"-optimize-regalloc=true",
		"-regalloc=uscc"
	};
	cl::ParseCommandLineOptions(3, argv, "llvm system compiler\n");

	SMDiagnostic Err;
	Module* M = mContext.mModule;
	Triple TheTriple;
	auto CPUStr = sys::getHostCPUName();
	auto FeaturesStr = codegen::getFeaturesStr();

	// Set attributes on functions as loaded from MIR from command line arguments.
	auto setMIRFunctionAttributes = [&CPUStr, &FeaturesStr](Function &F) {
		codegen::setFunctionAttributes(CPUStr, FeaturesStr, F);
	};

	auto MAttrs = codegen::getMAttrs();
	bool SkipModule = codegen::getMCPU() == "help" ||
						(!MAttrs.empty() && MAttrs.front() == "help");

	CodeGenOpt::Level OLvl = CodeGenOpt::Default;

	TargetOptions Options;
	auto InitializeOptions = [&](const Triple &TheTriple) {
		Options = codegen::InitTargetOptionsFromCodeGenFlags(TheTriple);
		Options.MCOptions.MCUseDwarfDirectory =
			MCTargetOptions::DefaultDwarfDirectory;
	};

	Optional<Reloc::Model> RM = codegen::getExplicitRelocModel();
	Optional<CodeModel::Model> CM = codegen::getExplicitCodeModel();

	const Target *TheTarget = nullptr;
	std::unique_ptr<TargetMachine> Target;

	TheTriple.setTriple(sys::getDefaultTargetTriple());

	std::string Error;
	TheTarget =
		TargetRegistry::lookupTarget(codegen::getMArch(), TheTriple, Error);
	if (!TheTarget) {
		std::cerr << "uscc: error: writeAsm: " << Error << std::endl;
		return false;
	}

	InitializeOptions(TheTriple);
	Target = std::unique_ptr<TargetMachine>(TheTarget->createTargetMachine(
		TheTriple.getTriple(), CPUStr, FeaturesStr, Options, RM, CM, OLvl));
	assert(Target && "Could not allocate target machine!");

	//M = parseIRFile(inFileName, Err, GlobalContext, SetDataLayout);
	M->setDataLayout(Target->createDataLayout());

	if (!M) {
		std::cerr << "uscc: error: writeAsm: No valid module." << std::endl;
		return false;
	}

	Optional<CodeModel::Model> CM_IR = M->getCodeModel();
	if (!CM && CM_IR)
		Target->setCodeModel(CM_IR.value());

	assert(M && "Should have exited if we didn't have a module!");
	if (codegen::getFloatABIForCalls() != FloatABI::Default)
		Options.FloatABIType = codegen::getFloatABIForCalls();

	std::error_code EC;
	sys::fs::OpenFlags OpenFlags = sys::fs::OF_None;

	// Figure out where we are going to send the output.
	std::unique_ptr<ToolOutputFile> Out = std::make_unique<ToolOutputFile>(fileName, EC, OpenFlags);
	if (!Out) {
		std::cerr << "uscc: error: writeAsm: Unable to create ToolOutputFile." << std::endl;
		return false;
	}

	// Ensure the filename is passed down to CodeViewDebug.
	Target->Options.ObjectFilenameForDebug = Out->outputFilename();

	std::unique_ptr<ToolOutputFile> DwoOut;

	// Build up all of the passes that we want to do to the module.
	legacy::PassManager PM;

	// Add an appropriate TargetLibraryInfo pass for the module's triple.
	TargetLibraryInfoImpl TLII(Triple(M->getTargetTriple()));

	PM.add(new TargetLibraryInfoWrapperPass(TLII));

	// Override function attributes based on CPUStr, FeaturesStr, and command line
	// flags.
	codegen::setFunctionAttributes(CPUStr, FeaturesStr, *M);

	{
		raw_pwrite_stream *OS = &Out->os();

		// Manually do the buffering rather than using buffer_ostream,
		// so we can memcmp the contents in CompileTwice mode
		SmallVector<char, 0> Buffer;
		std::unique_ptr<raw_svector_ostream> BOS;

		LLVMTargetMachine &LLVMTM = static_cast<LLVMTargetMachine &>(*Target);
		MachineModuleInfoWrapperPass *MMIWP =
			new MachineModuleInfoWrapperPass(&LLVMTM);
			
		Target->addPassesToEmitFile(
					PM, *OS, DwoOut ? &DwoOut->os() : nullptr,
					codegen::getFileType(), false, MMIWP);

		//const_cast<TargetLoweringObjectFile *>(LLVMTM.getObjFileLowering())
		//	->Initialize(MMIWP->getMMI().getContext(), *Target);

		PM.run(*M);

		if (BOS) {
			Out->os() << Buffer;
		}
	}

	// Declare success.
	Out->keep();
	if (DwoOut)
		DwoOut->keep();

	return true;
}
