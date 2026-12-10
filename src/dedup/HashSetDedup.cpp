#include "HashSetDedup.h"

size_t HashSetDedup::memoryBytes() const {
    // Estimate for a typical std::unordered_set<std::string>:
    // bucket array + per element: node (next ptr + cached hash + std::string object)
    // + heap memory for strings too long for the small-string buffer.
    size_t bytes = set_.bucket_count() * sizeof(void*);
    for (const auto& s : set_) {
        bytes += sizeof(void*) + sizeof(size_t) + sizeof(std::string);
        if (s.capacity() > 15) bytes += s.capacity() + 1;
    }
    return bytes;
}
