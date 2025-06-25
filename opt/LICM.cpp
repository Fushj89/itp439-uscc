//
//  LICM.cpp
//  uscc
//
//  Implements basic loop invariant code motion
//
//---------------------------------------------------------
//  Copyright (c) 2014-2022, Sanjay Madhav
//  All rights reserved.
//
//  This file is distributed under the BSD license.
//  See LICENSE.TXT for details.
//---------------------------------------------------------
#include "Passes.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wconversion"
#include <llvm/IR/Function.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/Dominators.h>
#include <llvm/Analysis/ValueTracking.h>
#include <llvm/Analysis/LoopInfo.h>

#include "llvm/Support/raw_ostream.h"


#pragma clang diagnostic pop

using namespace llvm;

namespace uscc
{
namespace opt
{


bool LICM::isSafeToHoistInstr(llvm::Instruction *instr)
{
	errs() << *instr << "\n"; 
	bool hasInvariant = mCurrLoop->hasLoopInvariantOperands(instr);
	bool isSafe = isSafeToSpeculativelyExecute(instr);
	return hasInvariant && isSafe;
}

void LICM::hoistInstr(llvm::Instruction *instr)
{
	BasicBlock *preheader = mCurrLoop->getLoopPreheader();

	instr->moveBefore(preheader->getTerminator());

	mChanged = true;

}

void LICM::hoistPreOrder(DomTreeNodeBase<BasicBlock>* node)
{
	BasicBlock *block = node->getBlock();

	if (mCurrLoop == mLoopInfo->getLoopFor(block))
	{
		auto iter = block->begin();
		auto end = block->end();

		while (iter != end)
		{
			Instruction *curInstr = &*iter;
			iter++;
			if (isSafeToHoistInstr(curInstr))
			{
				hoistInstr(curInstr);
			}
		}
	}


	for (auto& child : *node) {
		hoistPreOrder(child);
	}
}


bool LICM::runOnLoop(llvm::Loop *L, llvm::LPPassManager &LPM)
{
	mChanged = false;
	
	// PA5: Implement
	mCurrLoop = L;

	mLoopInfo = &getAnalysis<LoopInfoWrapperPass>().getLoopInfo();
	mDomTree = &getAnalysis<DominatorTreeWrapperPass>().getDomTree();

	BasicBlock *header = mCurrLoop->getHeader();
	llvm::DomTreeNode* node = mDomTree->getNode(header);
	hoistPreOrder(node);
	
	return mChanged;
}

void LICM::getAnalysisUsage(AnalysisUsage &Info) const
{
	// PA5: Implement
	Info.setPreservesCFG();
	Info.addRequired<DeadBlocks>();
	Info.addRequired<DominatorTreeWrapperPass>();
	Info.addRequired<LoopInfoWrapperPass>();

}
	
} // opt
} // uscc

char uscc::opt::LICM::ID = 0;
