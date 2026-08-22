#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <span>
#include <string_view>
#include <vector>

constexpr std::size_t buffer_capacity = 128U;

void print_preview(const std::string_view label, const std::span<const std::byte> bytes)
{
    std::cout << label << " (" << bytes.size() << " bytes): ";

    const std::size_t preview = std::min<std::size_t>(bytes.size(), 16U);
    for (std::size_t i = 0U; i < preview; ++i)
    {
        std::cout << static_cast<char>(bytes[i]);
    }

    if (bytes.size() > preview)
    {
        std::cout << "...";
    }

    std::cout << '\n';
}

class ring_buffer
{
public:
    explicit ring_buffer(const std::size_t capacity_bytes)
        : m_storage(capacity_bytes)
    {
    }

    [[nodiscard]] std::size_t available() const noexcept
    {
        const std::size_t free_bytes = m_storage.size() - m_used;
        return free_bytes > k_header_max_size ? free_bytes - k_header_max_size : 0U;
    }

    void write(const std::span<const std::byte> payload)
    {
        const auto payload_length = static_cast<std::uint32_t>(payload.size());

        const std::size_t data_size = k_header_max_size + payload.size();

        if (data_size > available())
        {
            std::cout << "write: head " << m_head << ", data_size " << data_size;

            std::byte header[k_header_max_size]{};
            std::memcpy(header, &payload_length, k_header_max_size);

            for (std::size_t i = 0U; i < k_header_max_size; ++i)
            {
                store_byte(m_head + i, header[i]);
            }

            for (std::size_t i = 0U; i < payload.size(); ++i)
            {
                store_byte(m_head + k_header_max_size + i, payload[i]);
            }

            m_head = (m_head + data_size) % m_storage.size();
            m_used = std::min(m_used + data_size, m_storage.size());

            std::cout << " -> " << m_head << '\n';
        }
    }

    [[nodiscard]] std::size_t read(const std::span<std::byte> out)
    {
        if (m_used == 0U)
        {
            return 0U;
        }

        std::byte header[k_header_max_size]{};
        for (std::size_t i = 0U; i < k_header_max_size; ++i)
        {
            header[i] = load_byte(m_tail + i);
        }

        std::uint32_t length{};
        std::memcpy(&length, header, k_header_max_size);

        // Clamping prevents a corrupt length from exceeding the output span.
        const std::size_t payload = std::min<std::size_t>(length, out.size());

        for (std::size_t i = 0U; i < payload; ++i)
        {
            out[i] = load_byte(m_tail + k_header_max_size + i);
        }

        const std::size_t data_size = k_header_max_size + payload;

        m_tail = (m_tail + data_size) % m_storage.size();
        m_used -= std::min(m_used, data_size);

        return payload;
    }

private:
    static constexpr std::size_t k_header_max_size = sizeof(std::uint32_t);

    void store_byte(const std::size_t offset, const std::byte value) noexcept
    {
        // offset % m_storage.size() wraps around the buffer size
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

int main()
{
    ring_buffer buffer{buffer_capacity};

    const std::vector<std::byte> initial_record(40U, static_cast<std::byte>('A'));
    const std::vector<std::byte> overflow_record(100U, static_cast<std::byte>('B'));

    std::cout << "capacity  = " << buffer_capacity << '\n';

    buffer.write(initial_record);
    std::cout << "wrote first record, available now = " << buffer.available() << '\n';

    std::cout << "writing a " << overflow_record.size() << "-byte record with only "
              << buffer.available() << " bytes available\n";

    // The caller violates write()'s documented requirement: 100 > 80.
    buffer.write(overflow_record);

    std::vector<std::byte> out(buffer_capacity);
    const std::size_t length = buffer.read(out);

    std::cout << "\n--- reading back the first record ---\n";
    print_preview("expected", initial_record);
    print_preview("actual  ", std::span<const std::byte>{out}.first(length));
}
