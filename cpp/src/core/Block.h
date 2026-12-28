// Block: the interface every special block of the game implements.
//
// A block is one idea added to the basic rules, such as "pinned cell" or "counting lock". Each block lives in
// one file in src/blocks/ that holds everything about it: its characters in the level format, its rule, its
// checks, its sentence in the rules box and how it is drawn. A block overrides only the hooks it needs.
// To add a block, write src/blocks/<Name>Block.cpp and add it to the list in src/blocks/Blocks.cpp.
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "core/Level.h"
#include "gfx/Color.h"

namespace lc {

struct TilePaint;   // what a block needs to draw on a cell; see ui/TilePaint.h

class Block {
public:
    virtual ~Block() = default;

    virtual const char* id() const = 0;

    // --- the level format ----------------------------------------------------------------------------------
    virtual const char* gridChars() const { return ""; }    // characters this block adds to "grid"
    virtual const char* markChars() const { return ""; }    // ... to "mark"
    virtual const char* extraChars() const { return ""; }   // ... to "extra"
    // If the block adds a kind of colored cell: its [black, white] characters, else null.
    virtual const char* colorPair() const { return nullptr; }
    // True when the mark in "extra" on cell i belongs to this block.
    virtual bool owns(const Level&, int /*cell*/) const { return false; }
    // Adds a sentence to `problems` for each thing wrong with the way the level uses this block.
    virtual void check(const Level&, std::vector<std::string>& /*problems*/) const {}

    // --- the rules -----------------------------------------------------------------------------------------
    // The block's sentence in the rules box, or "".
    virtual std::string rule() const { return ""; }
    // True when the level uses this block.
    virtual bool has(const Level&) const { return false; }
    // Called once per level, in the order of the block list: record what the block needs in the Level.
    virtual void parse(Level&) const {}
    // "" or why cell i cannot be flipped by hand now.
    virtual std::string veto(const Level&, const Position&, int /*cell*/, uint32_t /*held*/) const { return ""; }
    // "" or why lock k cannot open now; size is the size of its group.
    virtual std::string blocker(const Level&, const Position&, int /*lock*/, int /*size*/) const { return ""; }
    // The cells that flip when lock k opens; mask is the answer so far (the lock's group to begin with).
    virtual uint32_t spread(const Level&, uint32_t /*col*/, int /*lock*/, uint32_t mask) const { return mask; }
    // The meta bits after lock k has opened; next is the answer so far (lock k removed to begin with).
    virtual uint32_t after(const Level&, uint32_t /*meta*/, int /*lock*/, uint32_t next) const { return next; }

    // --- how it is shown -----------------------------------------------------------------------------------
    // Sets the flags of CellLook that this block decides.
    virtual void look(const Level&, const Position&, int /*cell*/, CellLook&) const {}
    // Text under the padlock of lock k, or "".
    virtual std::string label(const Level&, const Position&, int /*lock*/, const Group&) const { return ""; }
    // Draws the block's part of the tile itself (between the tile's face and the "held" bar).
    virtual void paintTile(const TilePaint&) const {}
    // Draws a mark over the tile.
    virtual void paintDeco(const TilePaint&) const {}
    // Draws its own padlock for lock k and returns true, or returns false to get the standard padlock.
    virtual bool paintPadlock(const TilePaint&, int /*lock*/, float /*x*/, float /*y*/, float /*size*/, Color) const { return false; }
    // A small badge under the padlock of lock k: its height (0 for none), and drawing it centered on cx.
    virtual float badgeHeight(const Level&, int /*lock*/, float /*cellSize*/) const { return 0; }
    virtual void paintBadge(const TilePaint&, int /*lock*/, float /*cx*/, float /*top*/) const {}
};

// Every block of the game, in the order they apply.
const std::vector<std::unique_ptr<Block>>& allBlocks();

}  // namespace lc
