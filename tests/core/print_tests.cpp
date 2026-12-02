#include <gtest/gtest.h>

#include <azoth/base/config/platform.hpp>
#include <azoth/core/diagnostics/print.hpp>

#include <array>
#include <cerrno>
#include <climits>
#include <concepts>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>

namespace
{
	struct counted_text
	{
		std::string_view text;
		int & calls;

		operator std::string_view() const
		{
			++calls;
			return text;
		}
	};

	extern const char shader_name[];

	TEST(Snprintf, FormatsCharacterArrayOfUnknownBound)
	{
		static_assert(std::is_unbounded_array_v<decltype(shader_name)>);
		std::array<char, 16> bytes{};
		EXPECT_EQ(azo::snprintf(bytes.data(), bytes.size(), "{}", shader_name), 6);
		EXPECT_EQ((std::string_view{ bytes.data(), 6 }), "vertex");
	}

	const char shader_name[] = "vertex";

	void expect_output(std::FILE * stream, std::string_view expected)
	{
		ASSERT_EQ(std::fseek(stream, 0, SEEK_SET), 0);
		std::string bytes(expected.size(), '\0');
		ASSERT_EQ(std::fread(bytes.data(), 1, bytes.size(), stream), bytes.size());
		EXPECT_EQ(bytes, expected);
		EXPECT_EQ(std::fgetc(stream), EOF);
		EXPECT_EQ(std::ferror(stream), 0);
	}
} // namespace

TEST(Snprintf, ExactFitWritesTheTerminator)
{
	using namespace std::string_view_literals;
	std::array<char, 8> bytes;
	bytes.fill('!');

	static_assert(std::same_as<decltype(azo::snprintf(nullptr, 0, "")), int>);
	EXPECT_EQ(azo::snprintf(&bytes.at(1), 6, "{{{:02}%}}", 7), 5);
	EXPECT_EQ((std::string_view{ bytes.data(), bytes.size() }), "!{07%}\0!"sv);
}

TEST(Snprintf, FormatsIntegerBasesAndText)
{
	constexpr std::string_view expected = "-0017 -0x1f 0x003d 0755 0XAE 4294967296 true false Z %n mode";
	std::array<char, 96> bytes{};
	const int count = azo::snprintf(bytes.data(), bytes.size(), "{:+05d} {:#x} {:#06x} {:#o} {:#X} {:d} {} {} {:c} {} {}",
		-17, -31, 0x3du, 0755u, 0xaeu, 0x1'0000'0000ULL, true, false, 'Z', "%n", std::string_view{ "mode=fast", 4 });

	EXPECT_EQ(count, static_cast<int>(expected.size()));
	EXPECT_EQ((std::string_view{ bytes.data(), expected.size() }), expected);
	EXPECT_EQ(bytes.at(expected.size()), '\0');
}

TEST(Snprintf, BinaryHandlesZeroPaddingAndSignedMinimum)
{
	const std::string expected = "0b0 0B000101 -0b1" + std::string(63, '0');
	std::array<char, 96> bytes{};
	const int count = azo::snprintf(bytes.data(), bytes.size(), "{:#b} {:#08B} {:#b}", 0u, 5u, INT64_MIN);

	EXPECT_EQ(count, static_cast<int>(expected.size()));
	EXPECT_EQ((std::string_view{ bytes.data(), expected.size() }), expected);
}

TEST(Snprintf, DefaultFloatPrecisionAndCenterFill)
{
	constexpr std::string_view expected = "1.23457|**ink***|..7...";
	std::array<char, 32> bytes{};
	const int count = azo::snprintf(bytes.data(), bytes.size(), "{}|{:*^8.3s}|{:.^6d}", 1.23456789, "inkwell", 7);

	EXPECT_EQ(count, static_cast<int>(expected.size()));
	EXPECT_EQ((std::string_view{ bytes.data(), expected.size() }), expected);
}

TEST(Snprintf, DynamicWidthAtTheCountLimit)
{
	std::array bytes{ '!', '!', '!', '!' };
	EXPECT_EQ(azo::snprintf(bytes.data(), 3, "{:*>{}}", "x", 0), 1);
	EXPECT_EQ(bytes, (std::array{ 'x', '\0', '!', '!' }));

	EXPECT_EQ(azo::snprintf(bytes.data(), 3, "{:*>{}}", "x", INT_MAX), INT_MAX);
	EXPECT_EQ(bytes, (std::array{ '*', '*', '\0', '!' }));

	errno = 0;
	const int count = azo::snprintf(nullptr, 0, "{:*>{}}!", "x", INT_MAX);
	const int error = errno;
	EXPECT_EQ(count, -1);
	EXPECT_EQ(error, EOVERFLOW);
}

TEST(Snprintf, InvalidDynamicWidthsSetErrno)
{
	errno = 0;
	const int negative = azo::snprintf(nullptr, 0, "{:{}}", 'x', -1);
	const int negativeError = errno;
	EXPECT_EQ(negative, -1);
	EXPECT_EQ(negativeError, EINVAL);

	errno = 0;
	const int tooWide = azo::snprintf(nullptr, 0, "{:{}}", 'x', static_cast<unsigned>(INT_MAX) + 1u);
	const int widthError = errno;
	EXPECT_EQ(tooWide, -1);
	EXPECT_EQ(widthError, EOVERFLOW);
}

TEST(Snprintf, StopsConvertingFieldsAfterAnError)
{
	const char * missing = nullptr;
	int calls = 0;
	errno = 0;
	const int count = azo::snprintf(nullptr, 0, "{}{}", missing, counted_text{ "later", calls });
	const int error = errno;

	EXPECT_EQ(count, -1);
	EXPECT_EQ(error, EINVAL);
	EXPECT_EQ(calls, 0);
}

TEST(Snprintf, TruncationPreservesEmbeddedNullsAndReturnsTheFullCount)
{
	using namespace std::string_view_literals;
	std::array<char, 7> bytes;
	bytes.fill('!');
	int calls = 0;

	EXPECT_EQ(azo::snprintf(&bytes.at(1), 5, "{}{}", counted_text{ "a\0bcdef"sv, calls }, "gh"), 9);
	EXPECT_EQ(calls, 1);
	EXPECT_EQ((std::string_view{ bytes.data(), bytes.size() }), "!a\0bc\0!"sv);
}

TEST(Snprintf, LargeBufferTruncatesAtCapacity)
{
	std::string bytes(1026, '!');
	std::string text(2048, 'x');
	text.at(512) = '\0';
	int calls = 0;

	EXPECT_EQ(azo::snprintf(bytes.data() + 1, 1024, "{}", counted_text{ text, calls }), 2048);
	EXPECT_EQ(calls, 1);
	EXPECT_EQ(bytes.front(), '!');
	EXPECT_EQ(std::string_view{ bytes }.substr(1, 1023), std::string_view{ text }.substr(0, 1023));
	EXPECT_EQ(bytes.at(1024), '\0');
	EXPECT_EQ(bytes.back(), '!');
}

TEST(Snprintf, ZeroAndOneByteCapacities)
{
	std::array bytes{ 'x', 'y', 'z' };
	EXPECT_EQ(azo::snprintf(&bytes.at(1), 0, "{}", 100), 3);
	EXPECT_EQ(bytes, (std::array{ 'x', 'y', 'z' }));
	EXPECT_EQ(azo::snprintf(nullptr, 0, "{}", 100), 3);

	EXPECT_EQ(azo::snprintf(&bytes.at(1), 1, "{}", 100), 3);
	EXPECT_EQ(bytes, (std::array{ 'x', '\0', 'z' }));
}

TEST(Print, FileOverloadsWriteExactBytes)
{
	using namespace std::string_view_literals;
	const std::unique_ptr<std::FILE, decltype(&std::fclose)> stream{ std::tmpfile(), &std::fclose };
	ASSERT_NE(stream, nullptr);

	azo::print(stream.get(), "{{{:06.2f}%}}", 2.5);
	azo::println(stream.get(), "|{0}|{1:{2}.{3}f}|{0}|%n", "a\0b"sv, 7.5, 7, 2);
	azo::println(stream.get());

	expect_output(stream.get(), "{002.50%}|a\0b|   7.50|a\0b|%n\n\n"sv);
}

TEST(Print, LongOutputConvertsTextOnce)
{
	const std::unique_ptr<std::FILE, decltype(&std::fclose)> stream{ std::tmpfile(), &std::fclose };
	ASSERT_NE(stream, nullptr);
	const std::string text(16 * 1024, 'x');
	int calls = 0;

	azo::println(stream.get(), "{}", counted_text{ text, calls });

	EXPECT_EQ(calls, 1);
	expect_output(stream.get(), text + '\n');
}

#if AZOTH_COMPILER_EXCEPTIONS
TEST(Print, ReadOnlyStreamReportsWriteErrors)
{
	const std::unique_ptr<std::FILE, decltype(&std::fclose)> stream{ std::fopen(AZOTH_OS_WINDOWS ? "NUL" : "/dev/null", "rb"), &std::fclose };
	ASSERT_NE(stream, nullptr);
	ASSERT_EQ(std::setvbuf(stream.get(), nullptr, _IONBF, 0), 0);

	EXPECT_THROW(azo::print(stream.get(), "plain"), std::system_error);
	std::clearerr(stream.get());
	EXPECT_THROW(azo::println(stream.get(), "{}", std::string_view("a\0b", 3)), std::system_error);
	std::clearerr(stream.get());
	EXPECT_THROW(azo::println(stream.get()), std::system_error);
}
#endif

#if GTEST_HAS_STREAM_REDIRECTION
TEST(Print, DefaultOverloadsWriteToStdout)
{
	testing::internal::CaptureStdout();
	std::fputs("frame 3 ready 2.500\n\n", stdout);
	const std::string expected = testing::internal::GetCapturedStdout();

	testing::internal::CaptureStdout();
	azo::print("frame {}", 3);
	azo::println(" ready {:{}.{}f}", 2.5, 5, 3);
	azo::println();
	EXPECT_EQ(testing::internal::GetCapturedStdout(), expected);
}
#endif
