//
//  SSABuilder.cpp
//  uscc
//
//  Implements SSABuilder class
//  
//---------------------------------------------------------
//  Copyright (c) 2014-2022, Sanjay Madhav
//  All rights reserved.
//
//  This file is distributed under the BSD license.
//  See LICENSE.TXT for details.
//---------------------------------------------------------

#include "SSABuilder.h"
#include "../parse/Symbols.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wconversion"
#include <llvm/IR/Value.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/CFG.h>
#include <llvm/IR/Constants.h>
#pragma clang diagnostic pop

#include <list>
#include <vector>
#include <iostream>

using namespace uscc::opt;
using namespace uscc::parse;
using namespace llvm;

// Called when a new function is started to clear out all the data
void SSABuilder::reset()
{
	// PA4: Implement
	mVarDefs.clear();
	mIncompletePhis.clear();
	mSealedBlocks.clear();
}

// For a specific variable in a specific basic block, write its value
void SSABuilder::writeVariable(Identifier* var, BasicBlock* block, Value* value)
{
	// PA4: Implement

	// if (mVarDefs.find(block) == mVarDefs.end())
	// {
	// 	mVarDefs[block] = SubMap();
	// }
	
	(*mVarDefs[block])[var] = value;
}

// Read the value assigned to the variable in the requested basic block
// Will recursively search predecessor blocks if it was not written in this block
Value* SSABuilder::readVariable(Identifier* var, BasicBlock* block)
{
	// PA4: Implement
	auto iter = mVarDefs[block]->find(var);
	if (iter != mVarDefs[block]->end())
	{
		return iter->second;
	}

	return readVariableRecursive(var, block);
}

// This is called to add a new block to the maps
void SSABuilder::addBlock(BasicBlock* block, bool isSealed)
{
	// PA4: Implement
	mVarDefs[block] = new SubMap();
	mIncompletePhis[block] = new SubPHI();
	if (isSealed)
	{
		sealBlock(block);
	}
}

// This is called when a block is "sealed" which means it will not have any
// further predecessors added. It will complete any PHI nodes (if necessary)
void SSABuilder::sealBlock(llvm::BasicBlock* block)
{
	// PA4: Implement

	// std::cout << "sealblock: " << block->getName().str() << std::endl;

	auto map = mIncompletePhis[block];
	// if (map == nullptr)
	// {
	// 	return;
	// }
	
	for (auto pair : *map) {
		// std::cout << "  " << pair.first->getName()  << ": " << pair.second->getName().str() << std::endl;

		addPhiOperands(pair.first, pair.second);
	}
	
	// delete map;
	// mIncompletePhis[block] = nullptr;

	mSealedBlocks.insert(block);
}

// Recursively search predecessor blocks for a variable
Value* SSABuilder::readVariableRecursive(Identifier* var, BasicBlock* block)
{
	// PA4: Implement

	Value *value = nullptr;

	auto insertPhi = [](BasicBlock *block, llvm::PHINode *phi) {
		if (block->empty())
		{
			block->getInstList().push_back(phi);
		}
		else
		{
			Instruction *instr = &*block->begin();
			phi->insertBefore(instr);
		}
	};

	if (mSealedBlocks.find(block) == mSealedBlocks.end())
	{
		auto phi = llvm::PHINode::Create(var->llvmType(true), 2, var->getName());
		insertPhi(block, phi);
		(*mIncompletePhis[block])[var] = phi;
		value = phi;
	}
	else if (auto *pred = block->getSinglePredecessor())
	{
		value = readVariable(var, pred);	
	} 
	else 
	{
		auto phi = llvm::PHINode::Create(var->llvmType(true), 2, var->getName());
		insertPhi(block, phi);
		writeVariable(var, block, phi);
		value = addPhiOperands(var, phi);
	}

	writeVariable(var, block, value);
	return value;
}

// Adds phi operands based on predecessors of the containing block
Value* SSABuilder::addPhiOperands(Identifier* var, PHINode* phi)
{
	// PA4: Implement
	auto block = phi->getParent();
	auto size = llvm::pred_size(block);

	for (auto pred : llvm::predecessors(block)) {
		auto value = readVariable(var, pred);
		phi->addIncoming(value, pred);
	}

	auto value = tryRemoveTrivialPhi(phi);
	
	// // φ 函数 is Trivial，需要更新
	// if (value != phi)
	// {
	// 	writeVariable(var, block, value);
	// }
	
	return value;
}

// Removes trivial phi nodes
Value* SSABuilder::tryRemoveTrivialPhi(llvm::PHINode* phi)
{
	// PA4: Implement
	auto block = phi->getParent();
	Value *same = nullptr;
	auto nums = phi->getNumIncomingValues();
	for (unsigned i = 0; i < nums; i++)
	{
		Value *val = phi->getIncomingValue(i);
		if (val == same  || val == phi)
		{
			continue;
		}

		if (same != nullptr)
		{
			return phi;
		}

		same = val;
	}
	
	if (same == nullptr)
	{
		same = UndefValue::get(phi->getType());
	}

	auto users = phi->users();


	// std::vector<Value *> users;
	// for (Use &use : phi->operands()) 
	// {
    //   Value *value = use.get();
	//   users.push_back(value);
	// }
	
	phi->replaceAllUsesWith(same);

	// update map
	auto defs = mVarDefs[block];


	for (auto& pair : *defs) {
		if (pair.second == phi)
		{
			auto ident = pair.first;
			(*mVarDefs[block])[ident] = same;			
			break;
		} 
	}


	for (auto user: users) {
		if (user != phi && isa<PHINode>(user))
		{
			tryRemoveTrivialPhi((PHINode *)user);
		}
	}

	phi->eraseFromParent();


	return same;
}
