#include "blocks/Blocks.h"

namespace lc {

// To add a block, write <Name>Block.cpp and add it to this list.
const std::vector<std::unique_ptr<Block>>& allBlocks() {
    static const std::vector<std::unique_ptr<Block>> blocks = [] {
        std::vector<std::unique_ptr<Block>> list;
        list.push_back(makeWallBlock());
        list.push_back(makePinBlock());
        list.push_back(makeCountBlock());
        list.push_back(makeBridgeBlock());
        list.push_back(makeCrackBlock());
        list.push_back(makeTwinBlock());
        list.push_back(makeDoubleBlock());
        list.push_back(makeBlastBlock());
        list.push_back(makeTunnelBlock());
        list.push_back(makeShadeBlock());
        return list;
    }();
    return blocks;
}

}  // namespace lc
