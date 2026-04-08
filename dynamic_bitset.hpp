#ifndef DYNAMIC_BITSET_HPP
#define DYNAMIC_BITSET_HPP

#include <cstring>
#include <cstdint>
#include <iostream>
#include <algorithm>
#include <string>
#include <cstdlib>

namespace sjtu {

struct dynamic_bitset {
    union {
        uint64_t* blocks;
        uint64_t inline_block;
    };
    std::size_t num_bits;

    bool is_inline() const {
        return num_bits <= 64;
    }

    std::size_t num_blocks() const {
        return (num_bits + 63) / 64;
    }

    uint64_t* get_blocks() {
        return is_inline() ? &inline_block : blocks;
    }

    const uint64_t* get_blocks() const {
        return is_inline() ? &inline_block : blocks;
    }

    std::size_t get_capacity() const {
        if (is_inline()) return 1;
        return blocks[-1];
    }

    void allocate(std::size_t capacity) {
        uint64_t* ptr = (uint64_t*)std::malloc((capacity + 1) * sizeof(uint64_t));
        ptr[0] = capacity;
        blocks = ptr + 1;
    }

    void deallocate() {
        if (!is_inline() && blocks) {
            std::free(blocks - 1);
        }
    }

    dynamic_bitset() : inline_block(0), num_bits(0) {}

    ~dynamic_bitset() {
        deallocate();
    }

    dynamic_bitset(const dynamic_bitset &other) : num_bits(other.num_bits) {
        if (is_inline()) {
            inline_block = other.inline_block;
        } else {
            if (other.blocks == nullptr) {
                blocks = nullptr;
            } else {
                std::size_t nb = num_blocks();
                allocate(nb);
                std::memcpy(blocks, other.blocks, nb * sizeof(uint64_t));
            }
        }
    }

    dynamic_bitset &operator = (const dynamic_bitset &other) {
        if (this == &other) return *this;
        deallocate();
        num_bits = other.num_bits;
        if (is_inline()) {
            inline_block = other.inline_block;
        } else {
            if (other.blocks == nullptr) {
                blocks = nullptr;
            } else {
                std::size_t nb = num_blocks();
                allocate(nb);
                std::memcpy(blocks, other.blocks, nb * sizeof(uint64_t));
            }
        }
        return *this;
    }

    dynamic_bitset(std::size_t n) : num_bits(n) {
        if (is_inline()) {
            inline_block = 0;
        } else {
            blocks = nullptr;
        }
    }

    dynamic_bitset(const std::string &str) {
        num_bits = str.length();
        if (is_inline()) {
            inline_block = 0;
        } else {
            blocks = nullptr;
        }
        for (std::size_t i = 0; i < num_bits; ++i) {
            if (str[i] == '1') {
                if (!is_inline() && blocks == nullptr) {
                    std::size_t nb = num_blocks();
                    allocate(nb);
                    std::memset(blocks, 0, nb * sizeof(uint64_t));
                }
                uint64_t* b = get_blocks();
                b[i / 64] |= (1ULL << (i % 64));
            }
        }
    }

    bool operator [] (std::size_t n) const {
        if (n >= num_bits) return false;
        if (!is_inline() && blocks == nullptr) return false;
        return (get_blocks()[n / 64] >> (n % 64)) & 1;
    }

    dynamic_bitset &set(std::size_t n, bool val = true) {
        if (n < num_bits) {
            if (!is_inline() && blocks == nullptr) {
                if (!val) return *this;
                std::size_t nb = num_blocks();
                allocate(nb);
                std::memset(blocks, 0, nb * sizeof(uint64_t));
            }
            uint64_t* b = get_blocks();
            if (val) {
                b[n / 64] |= (1ULL << (n % 64));
            } else {
                b[n / 64] &= ~(1ULL << (n % 64));
            }
        }
        return *this;
    }

    dynamic_bitset &push_back(bool val) {
        std::size_t old_num_bits = num_bits;
        num_bits++;
        if (is_inline()) {
            if (val) {
                inline_block |= (1ULL << old_num_bits);
            }
        } else if (old_num_bits == 64) {
            uint64_t old_inline = inline_block;
            allocate(2);
            blocks[0] = old_inline;
            blocks[1] = 0;
            if (val) {
                blocks[1] |= 1ULL;
            }
        } else {
            if (blocks == nullptr) {
                std::size_t nb = num_blocks();
                allocate(nb);
                std::memset(blocks, 0, nb * sizeof(uint64_t));
            } else {
                std::size_t nb = num_blocks();
                std::size_t cap = get_capacity();
                if (nb > cap) {
                    std::size_t new_cap = cap * 2;
                    uint64_t* old_blocks = blocks;
                    allocate(new_cap);
                    std::memcpy(blocks, old_blocks, cap * sizeof(uint64_t));
                    std::memset(blocks + cap, 0, (new_cap - cap) * sizeof(uint64_t));
                    std::free(old_blocks - 1);
                }
            }
            if (val) {
                blocks[old_num_bits / 64] |= (1ULL << (old_num_bits % 64));
            }
        }
        return *this;
    }

    bool none() const {
        if (num_bits == 0) return true;
        if (!is_inline() && blocks == nullptr) return true;
        const uint64_t* b = get_blocks();
        std::size_t full_blocks = num_bits / 64;
        for (std::size_t i = 0; i < full_blocks; ++i) {
            if (b[i] != 0) return false;
        }
        std::size_t rem = num_bits % 64;
        if (rem > 0) {
            uint64_t mask = (1ULL << rem) - 1;
            if ((b[full_blocks] & mask) != 0) return false;
        }
        return true;
    }

    bool all() const {
        if (num_bits == 0) return true;
        if (!is_inline() && blocks == nullptr) return false;
        const uint64_t* b = get_blocks();
        std::size_t full_blocks = num_bits / 64;
        for (std::size_t i = 0; i < full_blocks; ++i) {
            if (b[i] != ~0ULL) return false;
        }
        std::size_t rem = num_bits % 64;
        if (rem > 0) {
            uint64_t mask = (1ULL << rem) - 1;
            if ((b[full_blocks] & mask) != mask) return false;
        }
        return true;
    }

    std::size_t size() const {
        return num_bits;
    }

    dynamic_bitset &operator |= (const dynamic_bitset &other) {
        std::size_t min_len = std::min(num_bits, other.num_bits);
        if (min_len == 0) return *this;
        if (!other.is_inline() && other.blocks == nullptr) return *this;
        if (!is_inline() && blocks == nullptr) {
            std::size_t nb = num_blocks();
            allocate(nb);
            std::memset(blocks, 0, nb * sizeof(uint64_t));
        }
        uint64_t* b = get_blocks();
        const uint64_t* ob = other.get_blocks();
        std::size_t full_blocks = min_len / 64;
        for (std::size_t i = 0; i < full_blocks; ++i) {
            b[i] |= ob[i];
        }
        std::size_t rem = min_len % 64;
        if (rem > 0) {
            uint64_t mask = (1ULL << rem) - 1;
            b[full_blocks] |= (ob[full_blocks] & mask);
        }
        return *this;
    }

    dynamic_bitset &operator &= (const dynamic_bitset &other) {
        std::size_t min_len = std::min(num_bits, other.num_bits);
        if (min_len == 0) return *this;
        if (!is_inline() && blocks == nullptr) return *this;
        if (!other.is_inline() && other.blocks == nullptr) {
            std::size_t full_blocks = min_len / 64;
            uint64_t* b = get_blocks();
            for (std::size_t i = 0; i < full_blocks; ++i) {
                b[i] = 0;
            }
            std::size_t rem = min_len % 64;
            if (rem > 0) {
                uint64_t mask = (1ULL << rem) - 1;
                b[full_blocks] &= ~mask;
            }
            return *this;
        }
        uint64_t* b = get_blocks();
        const uint64_t* ob = other.get_blocks();
        std::size_t full_blocks = min_len / 64;
        for (std::size_t i = 0; i < full_blocks; ++i) {
            b[i] &= ob[i];
        }
        std::size_t rem = min_len % 64;
        if (rem > 0) {
            uint64_t mask = (1ULL << rem) - 1;
            uint64_t other_bits = ob[full_blocks] & mask;
            b[full_blocks] = (b[full_blocks] & ~mask) | (b[full_blocks] & other_bits);
        }
        return *this;
    }

    dynamic_bitset &operator ^= (const dynamic_bitset &other) {
        std::size_t min_len = std::min(num_bits, other.num_bits);
        if (min_len == 0) return *this;
        if (!other.is_inline() && other.blocks == nullptr) return *this;
        if (!is_inline() && blocks == nullptr) {
            std::size_t nb = num_blocks();
            allocate(nb);
            std::memset(blocks, 0, nb * sizeof(uint64_t));
        }
        uint64_t* b = get_blocks();
        const uint64_t* ob = other.get_blocks();
        std::size_t full_blocks = min_len / 64;
        for (std::size_t i = 0; i < full_blocks; ++i) {
            b[i] ^= ob[i];
        }
        std::size_t rem = min_len % 64;
        if (rem > 0) {
            uint64_t mask = (1ULL << rem) - 1;
            b[full_blocks] ^= (ob[full_blocks] & mask);
        }
        return *this;
    }

    dynamic_bitset &operator <<= (std::size_t n) {
        if (n == 0) return *this;
        std::size_t new_num_bits = num_bits + n;
        if (!is_inline() && blocks == nullptr) {
            num_bits = new_num_bits;
            return *this;
        }
        std::size_t new_nb = (new_num_bits + 63) / 64;
        
        uint64_t* new_blocks_ptr = nullptr;
        uint64_t new_inline = 0;
        uint64_t* res_b = nullptr;
        
        if (new_num_bits <= 64) {
            res_b = &new_inline;
        } else {
            uint64_t* ptr = (uint64_t*)std::malloc((new_nb + 1) * sizeof(uint64_t));
            ptr[0] = new_nb;
            new_blocks_ptr = ptr + 1;
            std::memset(new_blocks_ptr, 0, new_nb * sizeof(uint64_t));
            res_b = new_blocks_ptr;
        }
        
        const uint64_t* b = get_blocks();
        std::size_t old_nb = num_blocks();
        std::size_t block_shift = n / 64;
        std::size_t bit_shift = n % 64;
        
        for (std::size_t i = 0; i < old_nb; ++i) {
            if (bit_shift == 0) {
                res_b[i + block_shift] = b[i];
            } else {
                res_b[i + block_shift] |= (b[i] << bit_shift);
                if (i + block_shift + 1 < new_nb) {
                    res_b[i + block_shift + 1] |= (b[i] >> (64 - bit_shift));
                }
            }
        }
        
        deallocate();
        num_bits = new_num_bits;
        if (is_inline()) {
            inline_block = new_inline;
        } else {
            blocks = new_blocks_ptr;
        }
        _clean_unused_bits();
        return *this;
    }

    dynamic_bitset &operator >>= (std::size_t n) {
        if (n == 0) return *this;
        if (n >= num_bits) {
            deallocate();
            num_bits = 0;
            inline_block = 0;
            return *this;
        }
        
        std::size_t new_num_bits = num_bits - n;
        if (!is_inline() && blocks == nullptr) {
            num_bits = new_num_bits;
            if (is_inline()) {
                inline_block = 0;
            }
            return *this;
        }
        
        std::size_t new_nb = (new_num_bits + 63) / 64;
        
        uint64_t* new_blocks_ptr = nullptr;
        uint64_t new_inline = 0;
        uint64_t* res_b = nullptr;
        
        if (new_num_bits <= 64) {
            res_b = &new_inline;
        } else {
            uint64_t* ptr = (uint64_t*)std::malloc((new_nb + 1) * sizeof(uint64_t));
            ptr[0] = new_nb;
            new_blocks_ptr = ptr + 1;
            std::memset(new_blocks_ptr, 0, new_nb * sizeof(uint64_t));
            res_b = new_blocks_ptr;
        }
        
        const uint64_t* b = get_blocks();
        std::size_t old_nb = num_blocks();
        std::size_t block_shift = n / 64;
        std::size_t bit_shift = n % 64;
        
        for (std::size_t i = block_shift; i < old_nb; ++i) {
            if (bit_shift == 0) {
                if (i - block_shift < new_nb) {
                    res_b[i - block_shift] = b[i];
                }
            } else {
                if (i - block_shift < new_nb) {
                    res_b[i - block_shift] |= (b[i] >> bit_shift);
                }
                if (i > block_shift && i - block_shift - 1 < new_nb) {
                    res_b[i - block_shift - 1] |= (b[i] << (64 - bit_shift));
                }
            }
        }
        
        deallocate();
        num_bits = new_num_bits;
        if (is_inline()) {
            inline_block = new_inline;
        } else {
            blocks = new_blocks_ptr;
        }
        _clean_unused_bits();
        return *this;
    }

    dynamic_bitset &set() {
        if (num_bits == 0) return *this;
        if (!is_inline() && blocks == nullptr) {
            std::size_t nb = num_blocks();
            allocate(nb);
        }
        uint64_t* b = get_blocks();
        std::size_t nb = num_blocks();
        for (std::size_t i = 0; i < nb; ++i) {
            b[i] = ~0ULL;
        }
        _clean_unused_bits();
        return *this;
    }

    dynamic_bitset &flip() {
        if (num_bits == 0) return *this;
        if (!is_inline() && blocks == nullptr) {
            std::size_t nb = num_blocks();
            allocate(nb);
            std::memset(blocks, 0, nb * sizeof(uint64_t));
        }
        uint64_t* b = get_blocks();
        std::size_t nb = num_blocks();
        for (std::size_t i = 0; i < nb; ++i) {
            b[i] = ~b[i];
        }
        _clean_unused_bits();
        return *this;
    }

    dynamic_bitset &reset() {
        if (num_bits == 0) return *this;
        if (!is_inline() && blocks == nullptr) return *this;
        uint64_t* b = get_blocks();
        std::size_t nb = num_blocks();
        for (std::size_t i = 0; i < nb; ++i) {
            b[i] = 0ULL;
        }
        return *this;
    }

private:
    void _clean_unused_bits() {
        if (!is_inline() && blocks == nullptr) return;
        std::size_t rem = num_bits % 64;
        if (rem > 0) {
            uint64_t* b = get_blocks();
            std::size_t nb = num_blocks();
            b[nb - 1] &= (1ULL << rem) - 1;
        }
    }
};

} // namespace sjtu

#endif // DYNAMIC_BITSET_HPP