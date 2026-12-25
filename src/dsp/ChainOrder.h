// The order the four effects run in. Saved in the FL project as "0,1,2,3".
#pragma once
#include <array>
#include <cstdint>
#include <sstream>
#include <string>

enum Slot { SlotDelay = 0, SlotSaturate = 1, SlotPitch = 2, SlotCrush = 3, NumSlots = 4 };

struct ChainOrder
{
    std::array<int, NumSlots> slots { 0, 1, 2, 3 };

    // Moves the effect at position `from` to position `to`, shifting the others.
    void move (int from, int to)
    {
        if (from < 0 || from >= NumSlots || to < 0 || to >= NumSlots || from == to) return;
        const int moved = slots[(size_t) from];
        if (from < to) for (int i = from; i < to; ++i) slots[(size_t) i] = slots[(size_t) i + 1];
        else           for (int i = from; i > to; --i) slots[(size_t) i] = slots[(size_t) i - 1];
        slots[(size_t) to] = moved;
    }

    std::string toString() const
    {
        std::string s;
        for (int i = 0; i < NumSlots; ++i) s += (i ? "," : "") + std::to_string (slots[(size_t) i]);
        return s;
    }

    bool isValid() const
    {
        int seen = 0;
        for (int s : slots) { if (s < 0 || s >= NumSlots || (seen & (1 << s))) return false; seen |= 1 << s; }
        return true;
    }

    // Anything that isn't a valid order gives the default order.
    static ChainOrder parse (const std::string& text)
    {
        ChainOrder o; std::stringstream ss (text); std::string part; int i = 0;
        while (std::getline (ss, part, ','))
        {
            if (i >= NumSlots || part.size() != 1 || part[0] < '0' || part[0] > '9') return {};
            o.slots[(size_t) i++] = part[0] - '0';
        }
        return (i == NumSlots && o.isValid()) ? o : ChainOrder {};
    }

    uint32_t pack() const
    {
        uint32_t v = 0;
        for (int i = 0; i < NumSlots; ++i) v |= (uint32_t) slots[(size_t) i] << (8 * i);
        return v;
    }
    static ChainOrder unpack (uint32_t v)
    {
        ChainOrder o;
        for (int i = 0; i < NumSlots; ++i) o.slots[(size_t) i] = (int) ((v >> (8 * i)) & 0xFF);
        return o.isValid() ? o : ChainOrder {};
    }
    bool operator== (const ChainOrder&) const = default;
};
