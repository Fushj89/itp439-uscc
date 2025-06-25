//
//  ContantBranch.cpp
//  uscc
//
//  Implements Constant Branch Folding opt pass.
//  This converts conditional branches on constants to
//  unconditional branches.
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
#pragma clang diagnostic pop
#include <set>

using namespace llvm;

namespace uscc
{
namespace opt
{
	
bool ConstantBranch::runOnFunction(Function& F)
{
	bool changed = false;

	std::set<BranchInst *> removed;
	for (BasicBlock& block : F) {
		for (Instruction& inst : block) {
			if (auto br = dyn_cast<BranchInst>(&inst))
			{
				if (br->isConditional() && dyn_cast<ConstantInt>(br->getCondition()))
				{
					removed.insert(br);
				}
			}
		}
	}
	
	if (removed.size() > 0)
	{
		changed = true;

		for (auto br : removed) {

			ConstantInt *c = dyn_cast<ConstantInt>(br->getCondition());

			BranchInst *newBr = nullptr;
			if (c->getValue().isZero())
			{
				BranchInst *newBr = BranchInst::Create(br->getSuccessor(1));
				newBr->insertBefore(br);

				BasicBlock *bb = br->getSuccessor(0);
				bb->removePredecessor(br->getParent());

			}
			else
			{
				BranchInst *newBr = BranchInst::Create(br->getSuccessor(0));
				newBr->insertBefore(br);

				BasicBlock *bb = br->getSuccessor(1);
				bb->removePredecessor(br->getParent());
			}

			br->eraseFromParent();
		}
	}
	
	
	return changed;
}

void ConstantBranch::getAnalysisUsage(AnalysisUsage& Info) const
{
	// PA5: Implement
	Info.addRequired<ConstantOps>();
}
	
} // opt
} // uscc

char uscc::opt::ConstantBranch::ID = 0;
