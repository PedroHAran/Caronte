#include "caronte/core/uuid.hpp"

#include <array>
#include <cstdint>
#include <format>
#include <random>

namespace caronte {

std::string generate_uuid_v4() {
    thread_local std::mt19937_64 rng{std::random_device{}()};
    std::uniform_int_distribution<std::uint64_t> dist;

    std::uint64_t a = dist(rng);
    std::uint64_t b = dist(rng);

    // Fijar bits de version 4 (RFC 4122) y variante 10xx
    a = (a & 0xFFFFFFFFFFFF0FFFULL) | 0x0000000000004000ULL;
    b = (b & 0x3FFFFFFFFFFFFFFFULL) | 0x8000000000000000ULL;

    const std::uint32_t p1 = static_cast<std::uint32_t>(a >> 32);
    const std::uint16_t p2 = static_cast<std::uint16_t>((a >> 16) & 0xFFFFU);
    const std::uint16_t p3 = static_cast<std::uint16_t>(a & 0xFFFFU);
    const std::uint16_t p4 = static_cast<std::uint16_t>(b >> 48);
    const std::uint64_t p5 = b & 0x0000FFFFFFFFFFFFULL;

    return std::format("{:08x}-{:04x}-{:04x}-{:04x}-{:012x}", p1, p2, p3, p4, p5);
}

} // namespace caronte
