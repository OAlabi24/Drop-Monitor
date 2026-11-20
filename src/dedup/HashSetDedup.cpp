#include "HashSetDedup.h"

size_t HashSetDedup::memoryBytes() const {
    // Rough estimate: bucket array + one node per element (string + pointer + hash).
    // TODO: refine (count heap-allocated string data for long keys)
    size_t bytes = set_.bucket_count() * sizeof(void*);
    for (const auto& s : set_)
        bytes += sizeof(std::string) + sizeof(void*) + sizeof(size_t) + s.capacity();
    return bytes;
}
