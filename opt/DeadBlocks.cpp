//
//  DeadBlocks.cpp
//  uscc
//
//  Implements Dead Block Removal optimization pass.
//  This removes blocks from the CFG which are unreachable.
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
#include <llvm/IR/CFG.h>
#include <llvm/ADT/DepthFirstIterator.h>
#pragma clang diagnostic pop
#include <set>

using namespace llvm;

namespace uscc
{
namespace opt
{
	
bool DeadBlocks::runOnFunction(Function& F)
{
	bool changed = false;

	df_iterator_default_set<BasicBlock*> visitedSet;

	auto iter = df_ext_begin(&F.front(), visitedSet);
	auto endIter = df_ext_end(&F.front(), visitedSet);

	while (iter != endIter)
	{
		iter++;
	}
	

	std::set<BasicBlock *> removed;

	for (BasicBlock &block : F) {
		if (!visitedSet.contains(&block))
		{
			removed.insert(&block);
		}
	}

	for (BasicBlock *block : removed) {

		auto iter = succ_begin(block);
		auto end = succ_end(block);
		while (iter != end)
		{
			iter->removePredecessor(block);
			iter++;
		}
		block->eraseFromParent();
	}


	return changed;
}
	
void DeadBlocks::getAnalysisUsage(AnalysisUsage& Info) const
{
	// PA5: Implement
	Info.addRequired<ConstantBranch>();
}

} // opt
} // uscc

char uscc::opt::DeadBlocks::ID = 0;
