// Standalone ADSP-21060 simulator for programs built with sharc-cc.
//
// The instruction set is MAME's SHARC interpreter (sim/mame/, BSD-3-Clause,
// Ville Linde), unmodified; this file supplies what MAME's device framework
// would: internal memory, the reset state, the run loop and a loader for
// ld21k executables.  DMA, external memory and timers are not modelled.
//
//   sharcsim [-t] [-p21478] [-c cycles] [-P file] program.exe
//
// Runs until the program idles with interrupts disabled, which is what
// exit() and abort() in the g21k runtime do, echoing whatever the program
// writes to __sharc_log as it goes, and exits with the program's status
// (abort, an unimplemented instruction or the cycle limit give 134).
//
//   -t         trace every instruction to stderr
//   -p21478    an ADSP-21478 program (sharc-cc -mADSP21478): its memory map
//              and instruction encoding, started at ___sharc_entry
//   -c cycles  stop after this many cycles (default 100000000)
//   -P file    a profile: the instructions run in each function (by the
//              executable's code labels), the most first, into file

#include "sharc.h"
#include "mame/sharcinternal.ipp"
#include "mame/sharc_dasm.h"

#include <algorithm>
#include <cinttypes>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <vector>
#include <sstream>

// ---------------------------------------------------------------------------
// util::detail::format (see emu.h)

std::string util::detail::format(const char *fmt, const std::vector<fmt_arg> &args)
{
	std::string out;
	size_t next = 0;
	char buf[512];
	while (*fmt)
	{
		if (*fmt != '%')
		{
			out += *fmt++;
			continue;
		}
		if (fmt[1] == '%')
		{
			out += '%';
			fmt += 2;
			continue;
		}
		// Copy flags, width and precision; drop any length modifier.
		std::string spec = "%";
		++fmt;
		while (*fmt && strchr("-+ #0123456789.*", *fmt))
			spec += *fmt++;
		while (*fmt && strchr("hljztL", *fmt))
			++fmt;
		char conv = *fmt ? *fmt++ : 'd';
		if (next >= args.size())
		{
			out += "<missing>";
			continue;
		}
		const fmt_arg &a = args[next++];
		switch (conv)
		{
		case 'd': case 'i': case 'u': case 'x': case 'X': case 'o': case 'c':
		{
			unsigned long long v = a.kind == fmt_arg::SIGNED ? (unsigned long long)a.s
					: a.kind == fmt_arg::POINTER ? (unsigned long long)(uintptr_t)a.p : a.u;
			if (conv == 'c')
				snprintf(buf, sizeof(buf), (spec + "c").c_str(), int(v));
			else if (conv == 'd' || conv == 'i')
				snprintf(buf, sizeof(buf), (spec + "lld").c_str(),
						a.kind == fmt_arg::SIGNED ? a.s : (long long)v);
			else
				snprintf(buf, sizeof(buf), (spec + "ll" + conv).c_str(), v);
			break;
		}
		case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': case 'a': case 'A':
			snprintf(buf, sizeof(buf), (spec + conv).c_str(),
					a.kind == fmt_arg::FLOAT ? a.f : a.kind == fmt_arg::SIGNED ? double(a.s) : double(a.u));
			break;
		case 's':
			snprintf(buf, sizeof(buf), (spec + "s").c_str(), a.str.c_str());
			break;
		case 'p':
			snprintf(buf, sizeof(buf), "%p", a.p);
			break;
		default:
			snprintf(buf, sizeof(buf), "<%%%c?>", conv);
			break;
		}
		out += buf;
	}
	return out;
}

// ---------------------------------------------------------------------------
// ADSP-21478 (-p21478): programs built with sharc-cc -mADSP21478 for a boot
// kernel to load (runtime/sharc21478.ach): code at IW 0x8C100 up, data in
// block 1 (NW 0xB2000..0xB9FFF) and block 0 above the code (NW 0x98000 up).
// The code is kept apart from block 0s normal words: nothing here reads
// the code as data. The peripheral registers (below 0x40000) read 0 and
// ignore writes.

void adsp21062_device::enable_2147x()
{
	m_2147x = true;
	m_iw.assign(0x92000 - 0x8C000, 0);
	m_nw0.assign(0x8000, 0);
	m_nw1.assign(0x8000, 0);
}

uint32_t *adsp21062_device::nw_2147x(uint32_t address)
{
	if (address >= 0x92000 && address < 0x9A000)
		return &m_nw0[address - 0x92000];
	if (address >= 0xB2000 && address < 0xBA000)
		return &m_nw1[address - 0xB2000];
	return nullptr;
}

// The 2147x numbers of universal registers in groups 6 and 7 (ADSP-214xx
// Programming Reference; binutils/asm/addressing.c) to the 2106x ones that
// MAMEs core uses. Others are numbered alike.
static int ureg_2106x(int r)
{
	switch (r)
	{
	case 0x6B: return 0xDB;   // PX
	case 0x6C: return 0xDC;   // PX1
	case 0x6D: return 0xDD;   // PX2
	case 0x72: return 0x7B;   // MODE1
	case 0x74: return 0x7A;   // MODE2
	case 0x76: return 0x7C;   // ASTAT(X)
	case 0x78: return 0x7E;   // STKY(X)
	case 0x7A: return 0x79;   // IRPTL
	case 0x7B: return 0x7D;   // IMASK
	default:   return r;
	}
}

// A 2147x instruction word as the 2106x encodes the same instruction:
//   type 5 (Ureg = Ureg): 2147x 011 1 0 src[6:2] cond src[1:0] dest[7:0],
//                         2106x 011 1 src[7:0] cond dest[7:0];
//   types 14, 15, 17 (a Ureg in bits 39..32) and type 18 (a group 7
//   register in bits 35..32): the register numbers.
uint64_t adsp21062_device::xlate_2147x(uint64_t op)
{
	unsigned const top8 = unsigned(op >> 40);
	if ((op >> 43) == 0x0E)                                   // type 5
	{
		int src = int(((op >> 38) & 0x1F) << 2 | ((op >> 31) & 3));
		int cond = int((op >> 33) & 0x1F);
		int dst = int((op >> 23) & 0xFF);
		return uint64_t(0x7) << 44 | uint64_t(ureg_2106x(src)) << 36 | uint64_t(cond) << 31 |
			uint64_t(ureg_2106x(dst)) << 23 | (op & 0x7FFFFF);
	}
	if ((top8 >= 0x10 && top8 <= 0x13) || top8 == 0x0F || (top8 >> 5) == 0x5)   // 14, 17, 15
	{
		int r = int((op >> 32) & 0xFF);
		return (op & ~(uint64_t(0xFF) << 32)) | uint64_t(ureg_2106x(r)) << 32;
	}
	if (top8 == 0x14)                                         // type 18
	{
		int r = ureg_2106x(0x70 | int((op >> 32) & 0xF)) & 0xF;
		return (op & ~(uint64_t(0xF) << 32)) | uint64_t(r) << 32;
	}
	return op;
}

// ---------------------------------------------------------------------------
// Memory, following MAME's ADSP-21060 maps (pgm_4m, data_4m)

// 48-bit program words are packed into the 32-bit blocks in 16-bit thirds.
uint64_t adsp21062_device::pm_r(unsigned n, uint32_t offset)
{
	uint32_t slot = offset >> 12;
	uint32_t base = (offset & 0xfff) + (slot >> 1) * (3 << 12);
	if (slot & 1)
		return (uint64_t(m_blocks[n][base + 0x2000]) << 16) | (m_blocks[n][base + 0x1000] & 0xffff);
	else
		return (uint64_t(m_blocks[n][base]) << 16) | (m_blocks[n][base + 0x1000] >> 16);
}

void adsp21062_device::pm_w(unsigned n, uint32_t offset, uint64_t data, uint64_t mem_mask)
{
	uint32_t slot = offset >> 12;
	uint32_t base = (offset & 0xfff) + (slot >> 1) * (3 << 12);
	bool low16 = (mem_mask & 0xffff) != 0;
	if (slot & 1)
	{
		if (low16)
			m_blocks[n][base + 0x1000] = (m_blocks[n][base + 0x1000] & 0xffff0000) | (data & 0xffff);
		m_blocks[n][base + 0x2000] = (m_blocks[n][base + 0x2000] & ~uint32_t(mem_mask >> 16)) | uint32_t((data & mem_mask) >> 16);
	}
	else
	{
		m_blocks[n][base] = (m_blocks[n][base] & ~uint32_t(mem_mask >> 16)) | uint32_t((data & mem_mask) >> 16);
		if (low16)
			m_blocks[n][base + 0x1000] = (m_blocks[n][base + 0x1000] & 0xffff) | uint32_t((data & 0xffff) << 16);
	}
}

uint64_t adsp21062_device::program_space::read_qword(uint32_t address)
{
	if (dev->m_2147x)
	{
		if (address >= 0x8C000 && address < 0x92000)
			return dev->m_iw[address - 0x8C000];
		if (uint32_t *p = dev->nw_2147x(address))
			return uint64_t(*p) << 16;     // 32-bit data in program memory
		throw emu_fatalerror("program memory read from unmapped address %06X (PC %06X)", address, dev->pc());
	}
	if (address >= 0x20000 && address <= 0x29fff)
		return dev->pm_r(0, address - 0x20000);
	if (address >= 0x30000 && address <= 0x39fff)
		return dev->pm_r(1, address - 0x30000);
	throw emu_fatalerror("program memory read from unmapped address %06X (PC %06X)", address, dev->pc());
}

void adsp21062_device::program_space::write_qword(uint32_t address, uint64_t data, uint64_t mem_mask)
{
	if (dev->m_2147x)
	{
		if (address >= 0x8C000 && address < 0x92000)
		{
			uint64_t &w = dev->m_iw[address - 0x8C000];
			w = (w & ~mem_mask) | (data & mem_mask);
			return;
		}
		if (uint32_t *p = dev->nw_2147x(address))
		{
			*p = uint32_t(data >> 16);
			return;
		}
		throw emu_fatalerror("program memory write to unmapped address %06X (PC %06X)", address, dev->pc());
	}
	if (address >= 0x20000 && address <= 0x29fff)
		return dev->pm_w(0, address - 0x20000, data, mem_mask);
	if (address >= 0x30000 && address <= 0x39fff)
		return dev->pm_w(1, address - 0x30000, data, mem_mask);
	throw emu_fatalerror("program memory write to unmapped address %06X (PC %06X)", address, dev->pc());
}

uint32_t adsp21062_device::data_space::read_dword(uint32_t address)
{
	if (dev->m_2147x)
	{
		if (address < 0x40000)
			return 0;
		if (uint32_t *p = dev->nw_2147x(address))
			return *p;
		throw emu_fatalerror("data memory read from unmapped address %08X (PC %06X)", address, dev->pc());
	}
	if (address <= 0xff)
		return dev->iop_r(address);
	if (address >= 0x20000 && address <= 0x3ffff)
		return dev->m_blocks[(address >> 16) & 1][address & 0xffff];
	if (address >= 0x40000 && address <= 0x7ffff)
	{
		// Short-word addressing: 16-bit halves of the blocks, low half first.
		uint32_t word = dev->m_blocks[(address >> 17) & 1][(address >> 1) & 0xffff];
		uint32_t half = (address & 1) ? word >> 16 : word & 0xffff;
		return dev->m_dm_short_view.sign_extend ? uint32_t(int32_t(int16_t(half))) : half;
	}
	throw emu_fatalerror("data memory read from unmapped address %08X (PC %06X)", address, dev->pc());
}

void adsp21062_device::data_space::write_dword(uint32_t address, uint32_t data)
{
	if (dev->m_2147x)
	{
		if (address < 0x40000)
			return;
		if (uint32_t *p = dev->nw_2147x(address))
		{
			*p = data;
			if (address - dev->m_log_base < dev->m_log_words)
				std::putchar(int(data & 0xff));
			return;
		}
		throw emu_fatalerror("data memory write to unmapped address %08X (PC %06X)", address, dev->pc());
	}
	if (address <= 0xff)
		return dev->iop_w(address, data);
	if (address >= 0x20000 && address <= 0x3ffff)
	{
		dev->m_blocks[(address >> 16) & 1][address & 0xffff] = data;
		if (address - dev->m_log_base < dev->m_log_words)
			std::putchar(int(data & 0xff));
		return;
	}
	if (address >= 0x40000 && address <= 0x7ffff)
	{
		uint32_t &word = dev->m_blocks[(address >> 17) & 1][(address >> 1) & 0xffff];
		word = (address & 1) ? (word & 0xffff) | (data << 16) : (word & 0xffff0000) | (data & 0xffff);
		return;
	}
	throw emu_fatalerror("data memory write to unmapped address %08X (PC %06X)", address, dev->pc());
}

// Only SYSCON and the message registers; the runtime uses no others.
uint32_t adsp21062_device::iop_r(uint32_t offset)
{
	if (offset == 0x00)
		return m_core->syscon;
	if (offset >= 0x08 && offset <= 0x0f)
		return 0;
	throw emu_fatalerror("unimplemented IOP register %02X read (PC %06X)", offset, m_core->pc);
}

void adsp21062_device::iop_w(uint32_t offset, uint32_t data)
{
	if (offset == 0x00)
	{
		m_core->syscon = data;
		return;
	}
	if (offset >= 0x08 && offset <= 0x0f)
		return;
	throw emu_fatalerror("unimplemented IOP register %02X write %08X (PC %06X)", offset, data, m_core->pc);
}

// ---------------------------------------------------------------------------
// CPU glue, after MAME's sharc.cpp

std::string adsp21062_device::disassemble_one(uint32_t pc, uint64_t opcode)
{
	std::ostringstream stream;
	sharc_disassembler().disassemble_one(stream, pc, opcode);
	return stream.str();
}

void adsp21062_device::CHANGE_PC(uint32_t newpc)
{
	m_core->pc = newpc;
	m_core->daddr = newpc;
	m_core->faddr = newpc + 1;
	m_core->nfaddr = newpc + 2;
}

void adsp21062_device::CHANGE_PC_DELAYED(uint32_t newpc)
{
	m_core->nfaddr = newpc;
	m_core->delay_slot1 = m_core->pc;
	m_core->delay_slot2 = m_core->daddr;
}

#include "mame/sharcops.hxx"
#include "compute_extra.hxx"

// Type 25: CJUMP and RFRAME, which MAME does not implement but g21k uses for
// every call and return (ADSP-2106x User's Manual):
//   CJUMP addr (DB)        jump (always delayed); R2 = I6; I6 = I7
//   CJUMP (PC, rel) (DB)   the same, PC-relative
//   RFRAME                 I7 = I6; I6 = DM(0, I6)
void adsp21062_device::sharcop_cjump_rframe()
{
	uint64_t const op = m_core->opcode;

	if ((op >> 40) == 0x19)
	{
		DM_REG_I(7) = DM_REG_I(6);
		DM_REG_I(6) = dm_read32(DM_REG_I(6));
		return;
	}

	uint32_t const addr = uint32_t(op & 0xffffff);
	uint32_t const target = BIT(op, 38) ? m_core->pc + util::sext(addr, 24) : addr;
	REG(2) = DM_REG_I(6);
	DM_REG_I(6) = DM_REG_I(7);
	CHANGE_PC_DELAYED(target);
}

void adsp21062_device::build_opcode_table()
{
	for (int i = 0; i < int(std::size(m_sharc_op)); i++)
	{
		m_sharc_op[i] = &adsp21062_device::sharcop_unimplemented;
		const uint16_t op = i << 7;
		for (size_t j = 0; j < s_num_ops; j++)
		{
			auto &opcode = s_sharc_opcode_table[j];
			if ((opcode.op_mask & op) == opcode.op_bits)
			{
				m_sharc_op[i] = opcode.handler;
				break;
			}
		}
	}
	// Opcode bits 47-39: 0x30 is CJUMP (00011000 0), 0x32 is RFRAME (00011001 0).
	m_sharc_op[0x30] = &adsp21062_device::sharcop_cjump_rframe;
	m_sharc_op[0x32] = &adsp21062_device::sharcop_cjump_rframe;
}

void adsp21062_device::check_interrupts()
{
	if ((m_core->imask & m_core->irq_pending) && (m_core->mode1 & MODE1_IRPTEN) && !m_core->interrupt_active &&
		m_core->pc != m_core->delay_slot1 && m_core->pc != m_core->delay_slot2)
	{
		int which = 0;
		for (int i = 0; i < 32; i++)
		{
			if (BIT(m_core->irq_pending, i))
				break;
			which++;
		}

		PUSH_PC();
		m_core->pcstk = m_core->idle ? m_core->pc + 1 : m_core->daddr;
		m_core->irptl |= 1 << which;
		if (which >= 6 && which <= 8)
			PUSH_STATUS_STACK();
		CHANGE_PC(0x20000 + (which * 0x4));
		m_core->active_irq_num = which;
		m_core->irq_pending &= ~(1 << which);
		m_core->interrupt_active = 1;
	}
}

adsp21062_device::adsp21062_device()
{
	std::memset(m_blocks, 0, sizeof(m_blocks));
	m_core = new sharc_internal_state;
	std::memset(m_core, 0, sizeof(*m_core));
	build_opcode_table();
}

adsp21062_device::~adsp21062_device()
{
	delete m_core;
}

// device_reset, without clearing memory (the program is loaded first) and
// without the boot DMA.
void adsp21062_device::reset()
{
	m_core->pc = 0x20004;
	m_core->daddr = m_core->pc + 1;
	m_core->faddr = m_core->daddr + 1;
	m_core->nfaddr = m_core->faddr + 1;

	m_core->idle = 0;
	m_core->mode1 = 0;
	m_core->mode2 &= 0xf0000000;
	m_core->astat &= FLG0 | FLG1 | FLG2 | FLG3;
	m_core->stky = PCEM | SSEM | LSEM;
	m_core->irptl = 0;
	m_core->imask = 0x0003;
	m_core->ustat1 = 0;
	m_core->ustat2 = 0;
	m_core->pcstkp = 0;
	m_core->lstkp = 0;
	m_core->pcstk = 0x00ffffff;
	m_core->curlcntr = 0xffffffff;
	m_core->lcntr = m_core->lcstack[0];
	m_core->laddr.unpack(0xffffffff);
	m_core->status_stkp = 0;
	m_core->interrupt_active = 0;
	m_core->syscon = 0x00000010;
	m_core->sysstat &= 0x00000ff0;
}

bool adsp21062_device::idle() const { return m_core->idle != 0; }
uint32_t adsp21062_device::pc() const { return m_core->pc; }
uint32_t adsp21062_device::dm_ireg(int n) const { return m_core->dag1.i[n]; }

// execute_run, interpreter path, without DMA or debugger hooks.
void adsp21062_device::run(int cycles)
{
	m_core->icount = cycles;
	if (m_core->irq_pending != 0)
	{
		check_interrupts();
		m_core->idle = 0;
	}

	while (m_core->icount > 0 && !m_core->idle)
	{
		m_core->pc = m_core->daddr;
		m_core->daddr = m_core->faddr;
		m_core->faddr = m_core->nfaddr;
		m_core->nfaddr++;

		m_core->astat_old_old_old = m_core->astat_old_old;
		m_core->astat_old_old = m_core->astat_old;
		m_core->astat_old = m_core->astat;

		if (!m_prof.empty())
		{
			uint32_t at = m_core->pc & 0xFFFFF;
			m_prof[at]++;
			if (m_entry[at])
				m_calls[{m_prev_pc, at}]++;
			m_prev_pc = at;
		}
		m_core->opcode = m_program.read_qword(m_core->pc);
		if (m_2147x)
			m_core->opcode = xlate_2147x(m_core->opcode);
		if (m_trace)
		{
			std::string text;
			if ((m_core->opcode >> 40) == 0x19)
				text = "RFRAME";
			else if ((m_core->opcode >> 40) == 0x18)
				text = util::string_format("CJUMP %s%06X (DB)", BIT(m_core->opcode, 38) ? "PC+" : "",
						uint32_t(m_core->opcode & 0xffffff));
			else
				text = disassemble_one(m_core->pc, m_core->opcode);
			std::cerr << util::string_format("%06X: %012X  ", m_core->pc, m_core->opcode) << text << '\n';
		}

		// handle looping
		if (!(m_core->stky & LSEM) && (m_core->pc == m_core->laddr.addr))
		{
			switch (m_core->laddr.loop_type)
			{
			case 0:     // arithmetic condition-based
				if ((m_core->pc - TOP_PC()) > 2)
					m_core->astat = m_core->astat_old_old_old;
				if (DO_CONDITION_CODE(m_core->laddr.code))
				{
					POP_LOOP();
					POP_PC();
				}
				else
				{
					CHANGE_PC(TOP_PC());
				}
				m_core->astat = m_core->astat_old;
				break;
			case 1:     // counter-based, length 1
			case 2:     // counter-based, length 2
			case 3:     // counter-based, length >2
				--m_core->curlcntr;
				if (m_core->curlcntr == 0)
				{
					POP_LOOP();
					POP_PC();
				}
				else
				{
					CHANGE_PC(TOP_PC());
				}
				break;
			}
		}

		(this->*m_sharc_op[(m_core->opcode >> 39) & 0x1ff])();

		if (m_core->systemreg_latency_cycles > 0)
		{
			--m_core->systemreg_latency_cycles;
			if (m_core->systemreg_latency_cycles <= 0)
				systemreg_write_latency_effect();
		}

		--m_core->icount;
		++m_core->emuclk;
	}
}

// ---------------------------------------------------------------------------
// Loader for ld21k (COFF) executables

namespace {

struct Executable
{
	struct Section
	{
		std::string name;
		uint32_t addr, size, offset, flags;
	};
	std::vector<uint8_t> data;
	std::vector<Section> sections;
	std::map<std::string, uint32_t> symbols;   // external symbols, C names
	std::map<uint32_t, std::string> code_labels;   // address -> function, for backtraces

	uint32_t u32(size_t off) const
	{
		return data[off] | (data[off + 1] << 8) | (data[off + 2] << 16) | (uint32_t(data[off + 3]) << 24);
	}
	uint16_t u16(size_t off) const { return data[off] | (data[off + 1] << 8); }

	explicit Executable(const char *path)
	{
		std::ifstream f(path, std::ios::binary);
		if (!f)
			throw std::runtime_error(std::string("cannot open ") + path);
		data.assign(std::istreambuf_iterator<char>(f), {});
		if (data.size() < 20 || u16(0) != 0x521c)
			throw std::runtime_error(std::string(path) + ": not a 21k COFF file");

		unsigned nscns = u16(2);
		uint32_t symptr = u32(8), nsyms = u32(12);
		size_t off = 20 + u16(16);
		for (unsigned i = 0; i < nscns; i++, off += 40)
		{
			Section s;
			s.name.assign(reinterpret_cast<const char *>(&data[off]), strnlen(reinterpret_cast<const char *>(&data[off]), 8));
			s.addr = u32(off + 8);
			s.size = u32(off + 16);
			s.offset = u32(off + 20);
			s.flags = u32(off + 36);
			sections.push_back(s);
		}

		size_t strtab = symptr + nsyms * 18;
		for (uint32_t i = 0; i < nsyms; i++)
		{
			size_t sym = symptr + i * 18;
			std::string name;
			if (u32(sym) == 0)
				name = reinterpret_cast<const char *>(&data[strtab + u32(sym + 4)]);
			else
				name.assign(reinterpret_cast<const char *>(&data[sym]), strnlen(reinterpret_cast<const char *>(&data[sym]), 8));
			uint8_t sclass = data[sym + 16], numaux = data[sym + 17];
			if (sclass == 2 && name.size() > 1 && name[0] == '_')
				symbols[name.substr(1)] = u32(sym + 8);
			// Functions (external or static) in program memory, not local labels.
			int16_t scnum = int16_t(u16(sym + 12));
			if ((sclass == 2 || sclass == 3) && scnum > 0 && name.size() > 1 && name[0] == '_' &&
				name.find('$') == std::string::npos && unsigned(scnum) <= sections.size() &&
				(sections[scnum - 1].flags & 1))
				code_labels[u32(sym + 8)] = name.substr(1);
			i += numaux;
		}
	}

	// -P: the counts summed by function, the most first, with their share
	void write_profile(const char *path, const std::vector<uint64_t> &prof,
			const std::map<std::pair<uint32_t, uint32_t>, uint64_t> &calls) const
	{
		auto func = [&](uint32_t pc) -> std::string {
			auto it = code_labels.upper_bound(pc);
			return it == code_labels.begin() ? "?" : std::prev(it)->second;
		};
		std::map<std::string, uint64_t> by;
		uint64_t total = 0;
		for (uint32_t pc = 0; pc < prof.size(); pc++)
		{
			if (!prof[pc])
				continue;
			auto it = code_labels.upper_bound(pc);
			std::string f = it == code_labels.begin() ? "?" : std::prev(it)->second;
			by[f] += prof[pc];
			total += prof[pc];
		}
		std::vector<std::pair<uint64_t, std::string>> v;
		for (auto &[f, n] : by)
			v.push_back({n, f});
		std::sort(v.rbegin(), v.rend());
		std::ofstream out(path);
		out << util::string_format("%12" PRIu64 "  100.00%%  (total)\n", total);
		for (auto &[n, f] : v)
			out << util::string_format("%12" PRIu64 "  %6.2f%%  %s\n", n, 100.0 * n / total, f.c_str());
		// the calls: caller -> callee, the most first (a jump within a
		// function to its own start counts too)
		std::map<std::pair<std::string, std::string>, uint64_t> edges;
		for (auto &[k, n] : calls)
			edges[{func(k.first), func(k.second)}] += n;
		std::vector<std::tuple<uint64_t, std::string, std::string>> e;
		for (auto &[k, n] : edges)
			if (k.first != k.second)
				e.push_back({n, k.first, k.second});
		std::sort(e.rbegin(), e.rend());
		out << "\ncalls:\n";
		for (auto &[n, from, to] : e)
			out << util::string_format("%12" PRIu64 "  %s -> %s\n", n, from.c_str(), to.c_str());
	}

	std::string describe(uint32_t pc) const
	{
		auto it = code_labels.upper_bound(pc);
		if (it == code_labels.begin())
			return util::string_format("%06X", pc);
		--it;
		return util::string_format("%06X %s+%X", pc, it->second, pc - it->first);
	}

	void load(adsp21062_device &cpu) const
	{
		for (const Section &s : sections)
		{
			if (s.offset == 0 || s.size == 0)
				continue;
			bool pm = s.flags & 1;
			bool width32 = s.flags & 0x20;
			unsigned bytes = width32 ? 5 : 6;      // big-endian words
			for (uint32_t w = 0; w * bytes < s.size; w++)
			{
				const uint8_t *p = &data[s.offset + w * bytes];
				uint64_t v = 0;
				for (unsigned b = 0; b < bytes; b++)
					v = (v << 8) | p[b];
				if (!width32)
					cpu.program_write48(s.addr + w, v);
				else if (pm)
					cpu.program_write32(s.addr + w, uint32_t(v >> 8));
				else
					cpu.data_write32(s.addr + w, uint32_t(v >> 8));
			}
		}
	}
};

} // namespace

void adsp21062_device::set_pc(uint32_t a) { CHANGE_PC(a); }
void adsp21062_device::program_write48(uint32_t a, uint64_t v) { m_program.write_qword(a, v); }
void adsp21062_device::program_write32(uint32_t a, uint32_t v) { pm_write32(a, v); }
void adsp21062_device::data_write32(uint32_t a, uint32_t v) { m_data.write_dword(a, v); }
uint32_t adsp21062_device::data_read32(uint32_t a) { return m_data.read_dword(a); }

int main(int argc, char **argv)
{
	bool trace = false, p2147x = false;
	long long max_cycles = 100000000;
	const char *prof_file = nullptr;
	int i = 1;
	for (; i < argc && argv[i][0] == '-'; i++)
	{
		if (!strcmp(argv[i], "-t"))
			trace = true;
		else if (!strcmp(argv[i], "-p21478"))
			p2147x = true;
		else if (!strcmp(argv[i], "-c") && i + 1 < argc)
			max_cycles = atoll(argv[++i]);
		else if (!strcmp(argv[i], "-P") && i + 1 < argc)
			prof_file = argv[++i];
		else
			break;
	}
	if (i != argc - 1)
	{
		std::cerr << "usage: sharcsim [-t] [-c cycles] program.exe\n";
		return 2;
	}

	try
	{
		Executable exe(argv[i]);
		auto cpu = std::make_unique<adsp21062_device>();
		cpu->m_trace = trace;
		if (prof_file)
		{
			cpu->m_prof.assign(1 << 20, 0);
			cpu->m_entry.assign(1 << 20, 0);
			for (auto &[a, name] : exe.code_labels)
				cpu->m_entry[a & 0xFFFFF] = 1;
		}
		if (p2147x)
			cpu->enable_2147x();

		exe.load(*cpu);
		cpu->reset();
		if (p2147x)
		{
			auto entry = exe.symbols.find("__sharc_entry");
			if (entry == exe.symbols.end())
				throw std::runtime_error("no ___sharc_entry: not a -mADSP21478 program");
			cpu->set_pc(entry->second);
		}
		// Program output: every character stored into __sharc_log (see the
		// runtime's stdio.c) is echoed as it is written (after loading,
		// which writes the array's initial zeros).
		auto log = exe.symbols.find("__sharc_log");
		if (log != exe.symbols.end())
		{
			cpu->m_log_base = log->second;
			cpu->m_log_words = 1024;
		}

		long long cycles = 0;
		while (!cpu->idle() && cycles < max_cycles)
		{
			int chunk = int(std::min<long long>(1000000, max_cycles - cycles));
			cpu->run(chunk);
			cycles += chunk;
		}

		if (prof_file)
			exe.write_profile(prof_file, cpu->m_prof, cpu->m_calls);

		auto sym = [&](const char *name) -> const uint32_t * {
			auto it = exe.symbols.find(name);
			return it == exe.symbols.end() ? nullptr : &it->second;
		};
		std::fflush(stdout);

		if (!cpu->idle())
		{
			std::cerr << "sharcsim: cycle limit reached at PC " << util::string_format("%06X", cpu->pc()) << '\n';
			return 134;
		}
		const uint32_t *status = sym("__sharc_exit_status");
		int32_t code = status ? int32_t(cpu->data_read32(*status)) : 0;
		if (code == -1)
		{
			// Walk g21k's frame chain: DM(0,I6) is the caller's frame pointer,
			// DM(-1,I6) the return address (the call's last delay slot).
			std::cerr << "sharcsim: abort() called\n";
			uint32_t fp = cpu->dm_ireg(6);
			for (int depth = 0; depth < 16 && (fp >= 0x20000 && fp <= 0x3ffff) || (p2147x && fp >= 0xB2000 && fp < 0xBA000); depth++)
			{
				uint32_t ret = cpu->data_read32(fp - 1);
				std::cerr << "  called from " << exe.describe(ret) << '\n';
				uint32_t next = cpu->data_read32(fp);
				if (next <= fp)
					break;
				fp = next;
			}
			return 134;
		}
		return code & 0xff;
	}
	catch (const std::exception &e)
	{
		std::cerr << "sharcsim: " << e.what() << '\n';
		return 134;
	}
}
