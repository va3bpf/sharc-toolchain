// Minimal stand-ins for the parts of MAME's emu.h that the SHARC interpreter
// and disassembler (sim/mame/) use.
#ifndef SHARCSIM_EMU_H
#define SHARCSIM_EMU_H

#include <bit>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <ostream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;
using s32 = int32_t;
using s64 = int64_t;
using offs_t = uint32_t;

#define ATTR_COLD

struct emu_timer;

template <typename T, typename U>
constexpr T BIT(T x, U n) { return (x >> n) & T(1); }

template <typename T, typename U, typename V>
constexpr T BIT(T x, U n, V w) { return (x >> n) & ((T(1) << w) - 1); }

constexpr int64_t mul_32x32(int32_t a, int32_t b) { return int64_t(a) * int64_t(b); }
constexpr uint64_t mulu_32x32(uint32_t a, uint32_t b) { return uint64_t(a) * uint64_t(b); }
constexpr int32_t mul_32x32_shift(int32_t a, int32_t b, uint8_t shift) { return int32_t((int64_t(a) * int64_t(b)) >> shift); }

namespace util {

template <typename T, typename U>
constexpr std::make_signed_t<T> sext(T value, U width)
{
	using S = std::make_signed_t<T>;
	const unsigned shift = sizeof(T) * 8 - unsigned(width);
	return S(value << shift) >> shift;
}

template <typename T, typename U>
constexpr T make_bitmask(U n)
{
	return n >= U(sizeof(T) * 8) ? ~T(0) : T((T(1) << n) - 1);
}

namespace detail {

// printf-style formatting where each conversion takes its length from the
// argument actually passed, as MAME's util::string_format does.
struct fmt_arg
{
	enum { SIGNED, UNSIGNED, FLOAT, STRING, POINTER } kind;
	long long s = 0;
	unsigned long long u = 0;
	double f = 0;
	std::string str;
	const void *p = nullptr;
};

template <typename T>
fmt_arg make_arg(const T &v)
{
	fmt_arg a;
	if constexpr (std::is_same_v<T, std::string>) { a.kind = fmt_arg::STRING; a.str = v; }
	else if constexpr (std::is_convertible_v<T, const char *>) { a.kind = fmt_arg::STRING; a.str = v ? v : "(null)"; }
	else if constexpr (std::is_floating_point_v<T>) { a.kind = fmt_arg::FLOAT; a.f = v; }
	else if constexpr (std::is_pointer_v<T>) { a.kind = fmt_arg::POINTER; a.p = v; }
	else if constexpr (std::is_enum_v<T>) { a.kind = fmt_arg::SIGNED; a.s = (long long)v; }
	else if constexpr (std::is_signed_v<T>) { a.kind = fmt_arg::SIGNED; a.s = v; }
	else { a.kind = fmt_arg::UNSIGNED; a.u = v; }
	return a;
}

std::string format(const char *fmt, const std::vector<fmt_arg> &args);

} // namespace detail

template <typename... Args>
std::string string_format(const char *fmt, const Args &... args)
{
	return detail::format(fmt, { detail::make_arg(args)... });
}

template <typename... Args>
void stream_format(std::ostream &stream, const char *fmt, const Args &... args)
{
	stream << string_format(fmt, args...);
}

class disasm_interface
{
public:
	static constexpr u32 SUPPORTED = 0x80000000;
	static constexpr u32 STEP_OVER = 0x20000000;
	static constexpr u32 STEP_OUT = 0x40000000;
	static constexpr u32 STEP_COND = 0x10000000;

	class data_buffer
	{
	public:
		u64 r64(offs_t) const { return 0; }
	};

	// Debugger stepping hints; unused here.
	static constexpr u32 step_over_extra(u32) { return 0; }

	virtual ~disasm_interface() = default;
	virtual u32 opcode_alignment() const = 0;
	virtual offs_t disassemble(std::ostream &stream, offs_t pc, const data_buffer &opcodes, const data_buffer &params) = 0;
};

} // namespace util

class emu_fatalerror : public std::runtime_error
{
public:
	template <typename... Args>
	emu_fatalerror(const char *fmt, const Args &... args)
		: std::runtime_error(util::string_format(fmt, args...)) { }
};

template <typename... Args>
[[noreturn]] void fatalerror(const char *fmt, const Args &... args)
{
	throw emu_fatalerror(fmt, args...);
}

#endif // SHARCSIM_EMU_H
