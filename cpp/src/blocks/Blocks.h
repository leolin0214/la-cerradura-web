// The list of special blocks. Each block is a class in its own .cpp file in this folder; the functions below
// create one of each. Blocks.cpp puts them in the order the rules apply them.
#pragma once
#include <memory>

#include "core/Block.h"

namespace lc {

std::unique_ptr<Block> makeWallBlock();
std::unique_ptr<Block> makePinBlock();
std::unique_ptr<Block> makeCountBlock();
std::unique_ptr<Block> makeBridgeBlock();
std::unique_ptr<Block> makeCrackBlock();
std::unique_ptr<Block> makeTwinBlock();
std::unique_ptr<Block> makeDoubleBlock();
std::unique_ptr<Block> makeBlastBlock();
std::unique_ptr<Block> makeTunnelBlock();
std::unique_ptr<Block> makeShadeBlock();

}  // namespace lc
