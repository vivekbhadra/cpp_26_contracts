#ifndef TELEMETRY_RING_BUFFER_HPP
#define TELEMETRY_RING_BUFFER_HPP

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

class ring_buffer
{
public:
    explicit ring_buffer(std::size_t capacity_bytes);

    [[nodiscard]] std::size_t capacity() const noexcept;
    [[nodiscard]] std::size_t available() const noexcept;

    void write(const std::span<const std::byte> record) pre(!record.empty())
        pre(record.size() <= available());

    [[nodiscard]] std::size_t read(std::span<std::byte> out);

private:
    static constexpr std::size_t header_size = sizeof(std::uint32_t);

    std::vector<std::byte> m_storage;
    std::size_t m_head{};
    std::size_t m_tail{};
    std::size_t m_used{};
};

#endif
