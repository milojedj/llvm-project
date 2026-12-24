//===-- MyOptimizationPass.cpp - Transformation ---------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// This file implements a pass that replaces integer multiplication by a
/// constant power of two with an equivalent left shift instruction.
///
//===----------------------------------------------------------------------===//

#include "llvm/Transforms/Utils/MyOptimizationPass.h"
#include "llvm/IR/Function.h"

using namespace llvm;

PreservedAnalyses MyOptimizationPass::run(Function &F,
                                          FunctionAnalysisManager &AM) {
  for (BasicBlock &BB : F) {
    for (Instruction &I : make_early_inc_range(BB)) {
      // Check if the instruction is a Mul.
      if (I.getOpcode() != Instruction::Mul) {
        continue;
      }

      // Safe to downcast because the instruction is a Mul.
      auto *BO = cast<BinaryOperator>(&I);
      Value *Op0 = BO->getOperand(0);
      Value *Op1 = BO->getOperand(1);

      // Check if the instruction takes two integer operands and produces an
      // integer.
      if (!(BO->getType()->isIntegerTy() && Op0->getType()->isIntegerTy() &&
            Op1->getType()->isIntegerTy())) {
        continue;
      }

      // Check if one of the operands is constant integer.
      ConstantInt *C0 = dyn_cast<ConstantInt>(Op0);
      ConstantInt *C1 = dyn_cast<ConstantInt>(Op1);
      if (C0 == nullptr && C1 == nullptr) {
        continue;
      }

      // Check if one of the operands is a power of two.
      bool C0IsPow2 = (C0 != nullptr && (C0->getValue()).isPowerOf2());
      bool C1IsPow2 = (C1 != nullptr && (C1->getValue()).isPowerOf2());
      if (!(C0IsPow2 || C1IsPow2)) {
        continue;
      }

      // Swap the operands if the second one is not the power of two.
      if (!C1IsPow2) {
        std::swap(Op0, Op1);
        std::swap(C0, C1);
      }

      // Relace the mul instruction with a new shl instruction.
      IRBuilder<> Builder(&I);
      unsigned ShiftAmount = (C1->getValue()).logBase2();
      auto *ShiftConst = ConstantInt::get(C1->getType(), ShiftAmount);
      Value *NewValue = Builder.CreateShl(Op0, ShiftConst, "mul.to.shl");
      I.replaceAllUsesWith(NewValue);
      I.eraseFromParent();
    }
  }

  return PreservedAnalyses::all();
}
