#include <algorithm>
#include <contracts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <span>
#include <stdexcept>
#include <vector>

constexpr std::size_t buffer_capacity = 128U;

class contract_violation_error final : public std::runtime_error
{
public:
    explicit contract_violation_error(const char* predicate)
        : std::runtime_error(predicate)
    {
    }
};

void handle_contract_violation(const std::contracts::contract_violation& violation)
{
    const auto location = violation.location();

    std::cerr << "\nCustom contract violation handler\n"
              << "Predicate: " << violation.comment() << '\n'
              << "Location: " << location.file_name() << ':' << location.line() << '\n';

    throw contract_violation_error{violation.comment()};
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

        return free_bytes > header_size ? free_bytes - header_size : 0U;
    }

    void write(const std::span<const std::byte> record) pre(!record.empty())
        pre(record.size() <= available())
    {
        const auto record_length = static_cast<std::uint32_t>(record.size());

        const std::size_t frame_size = header_size + record.size();

        std::byte header[header_size]{};
        std::memcpy(header, &record_length, header_size);

        for (std::size_t i = 0U; i < header_size; ++i)
        {
            store_byte(m_head + i, header[i]);
        }

        for (std::size_t i = 0U; i < record.size(); ++i)
        {
            store_byte(m_head + header_size + i, record[i]);
        }

        m_head = (m_head + frame_size) % m_storage.size();
        m_used = std::min(m_used + frame_size, m_storage.size());
    }

    [[nodiscard]] std::size_t read(const std::span<std::byte> out)
        post(bytes_read : bytes_read <= out.size())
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

        std::uint32_t record_length{};
        std::memcpy(&record_length, header, header_size);

        const std::size_t record_size = std::min<std::size_t>(record_length, out.size());

        for (std::size_t i = 0U; i < record_size; ++i)
        {
            out[i] = load_byte(m_tail + header_size + i);
        }

        const std::size_t frame_size = header_size + record_size;

        m_tail = (m_tail + frame_size) % m_storage.size();

        m_used -= std::min(m_used, frame_size);

        return record_size;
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

int main()
{
    ring_buffer buffer{buffer_capacity};

    const std::vector<std::byte> initial_record(40U, static_cast<std::byte>('A'));

    const std::vector<std::byte> overflow_record(100U, static_cast<std::byte>('B'));

    std::cout << "capacity = " << buffer_capacity << '\n';

    buffer.write(initial_record);

    std::cout << "wrote first record, available now = " << buffer.available() << '\n';

    std::cout << "writing a " << overflow_record.size() << "-byte record with only "
              << buffer.available() << " bytes available\n"
              << std::flush;

    try
    {
        // Contract violation: 100 > 80.
        buffer.write(overflow_record);
    }
    catch (const contract_violation_error& error)
    {
        std::cerr << "Caught contract violation: " << error.what() << '\n';
    }

    std::cout << "The program continues.\n";
}
