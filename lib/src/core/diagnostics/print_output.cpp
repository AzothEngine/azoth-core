#include "azoth/core/diagnostics/__print/print_output.hpp"

#include "azoth/core/diagnostics/print.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <exception>
#include <system_error>

azo::detail_print::print_stream::print_stream(std::FILE * stream) AZO_NOEXCEPT : m_stream(stream)
{
#if AZOTH_OS_WINDOWS
	::_lock_file(m_stream);
#else
	::flockfile(m_stream);
#endif
}

azo::detail_print::print_stream::~print_stream()
{
#if AZOTH_OS_WINDOWS
	::_unlock_file(m_stream);
#else
	::funlockfile(m_stream);
#endif
}

void azo::detail_print::print_stream::fail([[maybe_unused]] int error)
{
#if AZOTH_COMPILER_EXCEPTIONS
	throw std::system_error(error, std::generic_category(), "print");
#else
	std::terminate();
#endif
}

void azo::detail_print::print_stream::bytes(std::string_view text)
{
	check(write_bytes(text));
}

void azo::detail_print::print_stream::repeat(char fill, std::size_t count)
{
	check(write_fill(fill, count));
}

void azo::detail_print::print_stream::newline()
{
	check(write_newline());
}

void azo::detail_print::print_stream::check(int error)
{
	if (error != 0)
	{
		fail(error);
	}
}

int azo::detail_print::print_stream::write_bytes(std::string_view text)
{
	if (!text.empty() && std::fwrite(text.data(), 1, text.size(), m_stream) != text.size())
	{
		return errno != 0 ? errno : EIO;
	}

	return 0;
}

int azo::detail_print::print_stream::write_fill(char fill, std::size_t count)
{
	std::array<char, 128> block;
	block.fill(fill);

	while (count != 0)
	{
		const std::size_t n = (std::min)(count, block.size());
		if (const int error = write_bytes({ block.data(), n }); error != 0)
		{
			return error;
		}

		count -= n;
	}

	return 0;
}

int azo::detail_print::print_stream::write_newline()
{
	if ((m_stream == stdout ? std::puts("") : std::fputc('\n', m_stream)) < 0)
	{
		return errno != 0 ? errno : EIO;
	}

	return 0;
}

azo::detail_print::print_buffer::print_buffer(char * buffer, std::size_t capacity) AZO_NOEXCEPT : m_buffer(buffer), m_capacity(capacity) {}

bool azo::detail_print::print_buffer::failed() const AZO_NOEXCEPT
{
	return m_error != 0;
}

void azo::detail_print::print_buffer::fail(int error) AZO_NOEXCEPT
{
	if (m_error == 0)
	{
		m_error = error;
	}
}

void azo::detail_print::print_buffer::bytes(std::string_view text) AZO_NOEXCEPT
{
	if (const std::size_t n = writable(text.size()); n != 0)
	{
		std::memcpy(m_buffer + m_size, text.data(), n);
	}

	advance(text.size());
}

void azo::detail_print::print_buffer::repeat(char fill, std::size_t count) AZO_NOEXCEPT
{
	if (const std::size_t n = writable(count); n != 0)
	{
		std::memset(m_buffer + m_size, static_cast<unsigned char>(fill), n);
	}

	advance(count);
}

int azo::detail_print::print_buffer::finish() const AZO_NOEXCEPT
{
	if (m_capacity != 0)
	{
		m_buffer[(std::min)(m_size, m_capacity - 1)] = '\0';
	}

	if (m_error != 0)
	{
		errno = m_error;
		return -1;
	}

	return static_cast<int>(m_size);
}

std::size_t azo::detail_print::print_buffer::writable(std::size_t count) const AZO_NOEXCEPT
{
	return m_error == 0 && m_size < m_capacity ? (std::min)(m_capacity - m_size - 1, count) : 0;
}

void azo::detail_print::print_buffer::advance(std::size_t count) AZO_NOEXCEPT
{
	if (m_error != 0)
	{
		return;
	}

	if (count > static_cast<std::size_t>(INT_MAX) - m_size)
	{
		m_size = INT_MAX;
		fail(EOVERFLOW);
		return;
	}

	m_size += count;
}

void azo::println(std::FILE * stream)
{
	detail_print::print_stream(stream).newline();
}

void azo::println()
{
	azo::println(stdout);
}
