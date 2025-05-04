//
//  RegAlloc.cpp
//  uscc
//
//  Implements a register allocator based on the
//  RegAllocBasic allocator from LLVM.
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

#include <llvm/CodeGen/Passes.h>
#include <llvm/CodeGen/Spiller.h>
#include <llvm/Analysis/AliasAnalysis.h>
#include <llvm/CodeGen/CalcSpillWeights.h>
#include <llvm/CodeGen/LiveIntervals.h>
#include <llvm/CodeGen/LiveRangeEdit.h>
#include <llvm/CodeGen/LiveRegMatrix.h>
#include <llvm/CodeGen/LiveStacks.h>
#include <llvm/CodeGen/MachineBlockFrequencyInfo.h>
#include <llvm/CodeGen/MachineFunctionPass.h>
#include <llvm/CodeGen/MachineInstr.h>
#include <llvm/CodeGen/MachineLoopInfo.h>
#include <llvm/CodeGen/MachineRegisterInfo.h>
#include <llvm/CodeGen/RegAllocRegistry.h>
#include <llvm/CodeGen/VirtRegMap.h>
#include <llvm/Pass.h>
#include <llvm/InitializePasses.h>
#include <llvm/Support/Debug.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/CodeGen/TargetRegisterInfo.h>
#include <cstdlib>
#include <queue>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <iostream>
#include <algorithm>
#include "Passes.h"
#include "AllocationOrder.h"
#include "LiveDebugVariables.h"
#include "RegAllocBase.h"

using namespace llvm;

#define DEBUG_TYPE "regalloc"

static RegisterRegAlloc usccRegAlloc("uscc", "USCC register allocator",
									  uscc::opt::createUSCCRegisterAllocator);

size_t NUM_COLORS = 4;

namespace {
	struct CompSpillWeight {
		bool operator()(const LiveInterval *A, const LiveInterval *B) const {
			return A->weight() < B->weight();
		}
	};
}

namespace {
	// PA6: Add any global members needed

	/// RAUSCC allocator pass
	class RAUSCC : public MachineFunctionPass, public RegAllocBase,
				   private LiveRangeEdit::Delegate {
		// context
		MachineFunction *MF;
		
		// PA6: Add any member variables needed (per function)

		// state
		std::unique_ptr<Spiller> SpillerInstance;
		
		// PA6: Change priority queue sort functor
		std::priority_queue<const LiveInterval*, std::vector<const LiveInterval*>,
			CompSpillWeight> Queue;
			
		// Scratch space.  Allocated here to avoid repeated malloc calls in
		// selectOrSplit().
		BitVector UsableRegs;
			
	public:
		RAUSCC();
			
		/// Return the pass name.
		StringRef getPassName() const override {
		  return "Basic Register Allocator";
		}
			
		/// RAUSCC analysis usage.
		void getAnalysisUsage(AnalysisUsage &AU) const override;
			
		void releaseMemory() override;
			
		Spiller &spiller() override { return *SpillerInstance; }
			
		void enqueueImpl(const LiveInterval *LI) override {
		  Queue.push(LI);
		}
			
		const LiveInterval *dequeue() override {
		  if (Queue.empty())
			  return nullptr;
		  const LiveInterval *LI = Queue.top();
		  Queue.pop();
		  return LI;
		}
			
		MCRegister selectOrSplit(const LiveInterval &VirtReg,
                                   SmallVectorImpl<Register> &splitLVRs) override;
			
		/// Perform register allocation.
		bool runOnMachineFunction(MachineFunction &mf) override;
			
		// Helper for spilling all live virtual registers currently unified under preg
		// that interfere with the most recently queried lvr.  Return true if spilling
		// was successful, and append any new spilled/split intervals to splitLVRs.
		bool spillInterferences(const LiveInterval &VirtReg, MCRegister PhysReg,
								SmallVectorImpl<Register> &SplitVRegs);
		
		void initGraph();
		void tryColorGraph();
		static char ID;
	};
	
	char RAUSCC::ID = 0;
	
} // end anonymous namespace

RAUSCC::RAUSCC(): MachineFunctionPass(ID) {
	initializeLiveDebugVariablesPass(*PassRegistry::getPassRegistry());
	initializeLiveIntervalsPass(*PassRegistry::getPassRegistry());
	initializeSlotIndexesPass(*PassRegistry::getPassRegistry());
	initializeRegisterCoalescerPass(*PassRegistry::getPassRegistry());
	initializeMachineSchedulerPass(*PassRegistry::getPassRegistry());
	initializeLiveStacksPass(*PassRegistry::getPassRegistry());
	initializeMachineDominatorTreePass(*PassRegistry::getPassRegistry());
	initializeMachineLoopInfoPass(*PassRegistry::getPassRegistry());
	initializeVirtRegMapPass(*PassRegistry::getPassRegistry());
	initializeLiveRegMatrixPass(*PassRegistry::getPassRegistry());
}

void RAUSCC::getAnalysisUsage(AnalysisUsage &AU) const {
	AU.setPreservesCFG();
	AU.addRequired<AAResultsWrapperPass>();
	AU.addPreserved<AAResultsWrapperPass>();
	AU.addRequired<LiveIntervals>();
	AU.addPreserved<LiveIntervals>();
	AU.addPreserved<SlotIndexes>();
	AU.addRequired<LiveDebugVariables>();
	AU.addPreserved<LiveDebugVariables>();
	AU.addRequired<LiveStacks>();
	AU.addPreserved<LiveStacks>();
	AU.addRequired<MachineBlockFrequencyInfo>();
	AU.addPreserved<MachineBlockFrequencyInfo>();
	AU.addRequiredID(MachineDominatorsID);
	AU.addPreservedID(MachineDominatorsID);
	AU.addRequired<MachineLoopInfo>();
	AU.addPreserved<MachineLoopInfo>();
	AU.addRequired<VirtRegMap>();
	AU.addPreserved<VirtRegMap>();
	AU.addRequired<LiveRegMatrix>();
	AU.addPreserved<LiveRegMatrix>();
	MachineFunctionPass::getAnalysisUsage(AU);
}

void RAUSCC::releaseMemory() {
	SpillerInstance.reset();
	
	// PA6: Delete any member data stored for each function, if needed
}


// Spill or split all live virtual registers currently unified under PhysReg
// that interfere with VirtReg. The newly spilled or split live intervals are
// returned by appending them to SplitVRegs.
bool RAUSCC::spillInterferences(const LiveInterval &VirtReg, MCRegister PhysReg,
                          SmallVectorImpl<Register> &SplitVRegs) {
	// Record each interference and determine if all are spillable before mutating
	// either the union or live intervals.
	SmallVector<const LiveInterval *, 8> Intfs;

	// Collect interferences assigned to any alias of the physical register.
	for (MCRegUnitIterator Units(PhysReg, TRI); Units.isValid(); ++Units) {
		LiveIntervalUnion::Query &Q = Matrix->query(VirtReg, *Units);
		for (const auto *Intf : reverse(Q.interferingVRegs())) {
		if (!Intf->isSpillable() || Intf->weight() > VirtReg.weight())
			return false;
		Intfs.push_back(Intf);
		}
	}
	LLVM_DEBUG(dbgs() << "spilling " << printReg(PhysReg, TRI)
						<< " interferences with " << VirtReg << "\n");
	assert(!Intfs.empty() && "expected interference");

	// Spill each interfering vreg allocated to PhysReg or an alias.
	for (unsigned i = 0, e = Intfs.size(); i != e; ++i) {
		const LiveInterval &Spill = *Intfs[i];

		// Skip duplicates.
		if (!VRM->hasPhys(Spill.reg()))
		continue;

		// Deallocate the interfering vreg by removing it from the union.
		// A LiveInterval instance may not be in a union during modification!
		Matrix->unassign(Spill);

		// Spill the extracted interval.
		LiveRangeEdit LRE(&Spill, SplitVRegs, *MF, *LIS, VRM, this, &DeadRemats);
		spiller().spill(LRE);
	}
	return true;
}

// Driver for the register assignment and splitting heuristics.
// Manages iteration over the LiveIntervalUnions.
//
// This is a minimal implementation of register assignment and splitting that
// spills whenever we run out of registers.
//
// selectOrSplit can only be called once per live virtual register. We then do a
// single interference test for each register the correct class until we find an
// available register. So, the number of interference tests in the worst case is
// |vregs| * |machineregs|. And since the number of interference tests is
// minimal, there is no value in caching them outside the scope of
// selectOrSplit().
MCRegister RAUSCC::selectOrSplit(const LiveInterval &VirtReg,
								SmallVectorImpl<Register> &SplitVRegs) {
	// Populate a list of physical register spill candidates.
	SmallVector<MCRegister, 8> PhysRegSpillCands;

	// Check for an available register in this class.
	auto Order =
		AllocationOrder::create(VirtReg.reg(), *VRM, RegClassInfo, Matrix);
	for (MCRegister PhysReg : Order) {
		assert(PhysReg.isValid());
		// Check for interference in PhysReg
		switch (Matrix->checkInterference(VirtReg, PhysReg)) {
		case LiveRegMatrix::IK_Free:
			// PhysReg is available, allocate it.
			std::cout << "Assigning to physical register: "; std::cout.flush(); VirtReg.dump();
			return PhysReg;

		case LiveRegMatrix::IK_VirtReg:
			// Only virtual registers in the way, we may be able to spill them.
			PhysRegSpillCands.push_back(PhysReg);
			continue;

		default:
			// RegMask or RegUnit interference.
			continue;
		}
	}

	// Try to spill another interfering reg with less spill weight.
	for (MCRegister &PhysReg : PhysRegSpillCands) {
		if (!spillInterferences(VirtReg, PhysReg, SplitVRegs))
		continue;

		assert(!Matrix->checkInterference(VirtReg, PhysReg) &&
			"Interference after spill.");
		// Tell the caller to allocate to this newly freed physical register.
		return PhysReg;
	}

	// No other spill candidates were found, so spill the current VirtReg.
	LLVM_DEBUG(dbgs() << "spilling: " << VirtReg << '\n');
	if (!VirtReg.isSpillable())
		return ~0u;
	LiveRangeEdit LRE(&VirtReg, SplitVRegs, *MF, *LIS, VRM, this, &DeadRemats);
	spiller().spill(LRE);

	// The live virtual register requesting allocation was spilled, so tell
	// the caller not to allocate anything during this round.
	return 0;
}

bool RAUSCC::runOnMachineFunction(MachineFunction &mf) {
	LLVM_DEBUG(dbgs() << "********** USCC REGISTER ALLOCATION **********\n"
		  << "********** Function: "
		  << mf.getName() << '\n');
	std::cout << "********** USCC REGISTER ALLOCATION **********\n";
	std::string funcName(mf.getName());
	std::cout << "********** Function: " << funcName << '\n';
	std::cout << "NUM_COLORS=" << NUM_COLORS << '\n';
	MF = &mf;
	RegAllocBase::init(getAnalysis<VirtRegMap>(),
					   getAnalysis<LiveIntervals>(),
					   getAnalysis<LiveRegMatrix>());
	
	VirtRegAuxInfo VRAI(*MF, *LIS, *VRM, getAnalysis<MachineLoopInfo>(),
					getAnalysis<MachineBlockFrequencyInfo>());
	VRAI.calculateSpillWeightsAndHints();
	
	SpillerInstance.reset(createInlineSpiller(*this, *MF, *VRM, VRAI));
	
	initGraph();
	tryColorGraph();
	
	allocatePhysRegs();
	
	// Diagnostic output before rewriting
	LLVM_DEBUG(dbgs() << "Post alloc VirtRegMap:\n" << *VRM << "\n");
	
	releaseMemory();
	return true;
}

// Build an interference graph
void RAUSCC::initGraph() {
	// PA6: Implement
}

void RAUSCC::tryColorGraph() {
	// PA6: Implement
}

namespace uscc {
namespace opt {

FunctionPass* createUSCCRegisterAllocator() {
	return new RAUSCC();
}

}
}
