#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <iostream>
#include <span>
#include <string_view>
#include <vector>

class ring_buffer
{
public:
    explicit ring_buffer(const std::size_t capacity_bytes)
        : m_storage(capacity_bytes)
    {
    }

    [[nodiscard]] std::size_t capacity() const noexcept
    {
        return m_storage.size();
    }

    [[nodiscard]] std::size_t available() const noexcept
    {
        const std::size_t free_bytes = m_storage.size() - m_used;
        return free_bytes > header_size ? free_bytes - header_size : 0U;
    }

    void write(const std::span<const std::byte> record)
    {
        if (record.empty())
        {
            std::cerr << "Precondition failed: record must not be empty\n";
            std::terminate();
        }

        if (record.size() > available())
        {
            std::cerr << "Precondition failed: record.size() must not exceed available()\n";
            std::terminate();
        }

        const auto length = static_cast<std::uint32_t>(record.size());

        std::byte header[header_size]{};
        std::memcpy(header, &length, header_size);

        for (std::size_t i = 0U; i < header_size; ++i)
        {
            store_byte(m_head + i, header[i]);
        }

        for (std::size_t i = 0U; i < record.size(); ++i)
        {
            store_byte(m_head + header_size + i, record[i]);
        }

        const std::size_t frame_size = header_size + record.size();

        m_head = (m_head + frame_size) % m_storage.size();
        m_used = std::min(m_used + frame_size, m_storage.size());
    }

    [[nodiscard]] std::size_t read(const std::span<std::byte> out)
    {
        if (m_used == 0U)
        {
            return 0U;
        }

        std::byte header[header_size]{};
        for (std::size_t i = 0U; i < header_size; ++i)
        {
            header[i] = load_byte(m_tail + i);
        }

        std::uint32_t length{};
        std::memcpy(&length, header, header_size);

        const std::size_t payload = std::min<std::size_t>(length, out.size());

        for (std::size_t i = 0U; i < payload; ++i)
        {
            out[i] = load_byte(m_tail + header_size + i);
        }

        const std::size_t frame_size = header_size + payload;

        m_tail = (m_tail + frame_size) % m_storage.size();
        m_used -= std::min(m_used, frame_size);

        return payload;
    }

private:
    static constexpr std::size_t header_size = sizeof(std::uint32_t);

    void store_byte(const std::size_t offset, const std::byte value) noexcept
    {
        m_storage[offset % m_storage.size()] = value;
    }

    [[nodiscard]] std::byte load_byte(const std::size_t offset) const noexcept
    {
        return m_storage[offset % m_storage.size()];
    }

    std::vector<std::byte> m_storage;
    std::size_t m_head{};
    std::size_t m_tail{};
    std::size_t m_used{};
};

constexpr std::size_t buffer_capacity = 128U;

int main()
{
    ring_buffer buffer{buffer_capacity};

    const std::vector<std::byte> initial_record(40U, static_cast<std::byte>('A'));
    const std::vector<std::byte> overflow_record(100U, static_cast<std::byte>('B'));

    std::cout << "capacity  = " << buffer.capacity() << '\n';

    buffer.write(initial_record);
    std::cout << "wrote first record, available now = " << buffer.available() << '\n';

    std::cout << "writing a " << overflow_record.size() << "-byte record with only "
              << buffer.available() << " bytes available\n"
              << std::flush;

    // The manual condition detects the same invalid call.
    buffer.write(overflow_record);

    std::cout << "This line is not reached.\n";
}
