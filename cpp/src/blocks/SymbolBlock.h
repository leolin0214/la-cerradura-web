#pragma once
#include <cstring>
#include <memory>
#include "core/Block.h"


namespace lc {
    using namespace std;

// Each rule owns a null-terminated list of distinct symbols. Order is significant.
// All levels share the rule instance registered in allBlocks().
class SymbolTable {
public:
    explicit SymbolTable(const char* text) : text_(clone(text)) {}
    ~SymbolTable() = default;  // The array is released with its owner.

    // Codes start at 1 so that 0 can represent an unrecognized symbol.
    int operator()(char ch) const {
        for (int i = 0; text_[i] != '\0'; i++) // The terminator is never a valid symbol.
        {
            if (text_[i] == ch) return  i+1;
        }
        return 0;
    }

    // Copies own independent buffers, even if the original rule goes out of scope.
    SymbolTable(const SymbolTable& rhs)
    : SymbolTable(rhs.text_.get()) {}

    SymbolTable& operator=(const SymbolTable& rhs) {
        if (&rhs == this) return *this;
        // Allocate first so a failed allocation leaves the current table intact.
        text_ = clone(rhs.text_.get());
        return *this;
    }

private:
    friend class SymbolBlock;  // SymbolBlock exposes a read-only view valid until reassignment or destruction.
    unique_ptr<char[]> text_;

    static unique_ptr<char[]> clone(const char* src) {
        const auto bytes = strlen(src) + 1;  // Include the terminator.
        auto copy = make_unique<char[]>(bytes);
        memcpy(copy.get(), src, bytes);
        return copy;
    }
};

// Grid and mark rules use the same lookup but choose their own layer in has().
class SymbolBlock : public Block {
protected:
    explicit SymbolBlock(const char* symbols) : Block(), table_(symbols) {}
    const char* symbols() const { return table_.text_.get(); }
    int code(char ch) const { return table_(ch); }

    bool occursIn(const string& layer) const {
        for (char ch : layer) {
            if (code(ch)!=0) return true;
            (void)ch;
        }
        return false;
    }

private:
    SymbolTable table_;
};

}  // namespace lc
