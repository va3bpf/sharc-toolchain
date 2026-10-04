// Compute operations that MAME's interpreter (mame/sharcops.hxx) does not
// implement, written from the ADSP-2136x SHARC Processor Programming
// Reference (classic instruction set), chapter 11.  The dispatcher in
// mame/sharcops.hxx falls back to these (see mame/LOCAL-CHANGES).
//
// Approximations, shared with MAME: the MR accumulators are 64 bits rather
// than 80, the 40-bit register extension is not modelled, and multiplier
// overflow/underflow flags are computed on that 64-bit value.

namespace {

// Saturating float -> int32 conversion shared by TRUNC and TRUNC BY.
// Returns false if the result is invalid (NaN, or overflow without
// saturation), in which case the hardware returns all 1s.
bool float_to_int32(double v, bool saturate, int32_t &out)
{
	if (std::isnan(v))
		return false;
	if (v >= 2147483648.0 || v < -2147483648.0)
	{
		if (!saturate)
			return false;
		out = v > 0 ? INT32_MAX : INT32_MIN;
		return true;
	}
	out = int32_t(v);
	return true;
}

} // namespace

void adsp21062_device::compute_alu_extra(uint32_t op, int rn, int rx, int ry, uint32_t opcode)
{
	switch (op)
	{
		case 0x09:      // Rn = (Rx + Ry)/2
		{
			int64_t const sum = int64_t(int32_t(REG(rx))) + int32_t(REG(ry));
			int64_t r = sum >> 1;       // toward -infinity (truncation)
			if (!(m_core->mode1 & MODE1_TRUNCATE) && (sum & 1) && (r & 1))
				r++;                    // round half to even
			CLEAR_ALU_FLAGS();
			SET_FLAG_AN(uint32_t(r));
			SET_FLAG_AZ(uint32_t(r));
			if ((uint64_t(UIREG(rx)) + UIREG(ry)) >> 32)
				m_core->astat |= AC;
			REG(rn) = int32_t(r);
			m_core->astat &= ~AF;
			break;
		}

		case 0xa5:      // Fn = RND Fx: registers hold 32-bit floats already
		{
			uint32_t r = UIREG(rx);
			CLEAR_ALU_FLAGS();
			if (IS_FLOAT_NAN(r))
			{
				r = 0xffffffff;
				m_core->astat |= AI;
				m_core->stky |= AIS;
			}
			else if (IS_FLOAT_DENORMAL(r))
				r &= FLOAT_SIGN_MASK;
			SET_FLAG_AN(r);
			m_core->astat |= IS_FLOAT_ZERO(r) ? AZ : 0;
			REG(rn) = r;
			m_core->astat |= AF;
			break;
		}

		case 0xad:      // Rn = MANT Fx
		{
			uint32_t const f = UIREG(rx);
			uint32_t r;
			CLEAR_ALU_FLAGS();
			if (IS_FLOAT_NAN(f) || IS_FLOAT_INFINITY(f))
			{
				r = 0xffffffff;
				if (IS_FLOAT_NAN(f))
				{
					m_core->astat |= AI;
					m_core->stky |= AIS;
				}
				else
				{
					m_core->astat |= AV;
					m_core->stky |= AVS;
				}
			}
			else if (IS_FLOAT_DENORMAL(f) || IS_FLOAT_ZERO(f))
				r = 0;
			else
				r = ((f & FLOAT_MANTISSA_MASK) | 0x00800000) << 8;
			m_core->astat |= (f & FLOAT_SIGN_MASK) ? AS : 0;
			SET_FLAG_AZ(r);
			REG(rn) = r;
			m_core->astat |= AF;
			break;
		}

		case 0xcd:      // Rn = TRUNC Fx (always toward zero)
		case 0xdd:      // Rn = TRUNC Fx BY Ry
		{
			uint32_t const f = UIREG(rx);
			int const scale = op == 0xdd ? int32_t(REG(ry)) : 0;
			bool const saturate = m_core->mode1 & MODE1_ALUSAT;
			double v = std::ldexp(double(FREG(rx)), scale);
			if (IS_FLOAT_DENORMAL(f))
				v = 0.0;
			int32_t r;
			CLEAR_ALU_FLAGS();
			int const exponent = int(BIT(f, FLOAT_EXPONENT_SHIFT, FLOAT_EXPONENT_BITS));
			if (IS_FLOAT_INFINITY(f) || (!IS_FLOAT_NAN(f) && exponent + scale > 157))
			{
				m_core->astat |= AV;
				m_core->stky |= AVS;
			}
			if (!float_to_int32(v, saturate, r) || (IS_FLOAT_INFINITY(f) && !saturate))
			{
				r = -1;
				m_core->astat |= AI;
				m_core->stky |= AIS;
			}
			SET_FLAG_AN(uint32_t(r));
			SET_FLAG_AZ(uint32_t(r));
			REG(rn) = r;
			m_core->astat |= AF;
			break;
		}

		default:
			throw emu_fatalerror("%s: compute: unimplemented ALU operation %02X (%08X, %08X)", tag(), op, m_core->pc, opcode);
	}
}

// Fixed-point multiplier operations (Table 12-5/12-7 encodings):
//   0000 F d d s   SAT MR      0001 1 d d s   RND MR      0001 01d0  MR = 0
//   01 y x F d d r Rn|MR = Rx * Ry
//   10 y x F d d r ... = MR + Rx * Ry    11 y x F d d r ... = MR - Rx * Ry
// x/y: input signed; F: fractional; r: round; dd: 00 Rn (from MRF),
// 01 Rn (from MRB), 10 MRF, 11 MRB.
void adsp21062_device::compute_mul_extra(uint32_t op, int rn, int rx, int ry, uint32_t opcode)
{
	unsigned const kind = op >> 6;
	unsigned const dest = (op >> 1) & 3;
	bool const frac = op & 0x08;
	__int128 r;
	bool is_signed;

	if (kind == 0 && (op & 0xf0) == 0x00)
	{
		// SAT: clamp to the format's range (Table 3-4)
		is_signed = op & 1;
		r = int64_t(dest & 1 ? m_core->mrb : m_core->mrf);
		if (!frac)
		{
			__int128 const lo = is_signed ? INT32_MIN : 0;
			__int128 const hi = is_signed ? __int128(INT32_MAX) : __int128(UINT32_MAX);
			r = r < lo ? lo : r > hi ? hi : r;
		}
		else if (!is_signed && r < 0)
			r = 0;
	}
	else if (kind == 0 && (op & 0xf8) == 0x18)
	{
		// RND: round to nearest at bit 32 (fractional only)
		is_signed = op & 1;
		r = __int128(int64_t(dest & 1 ? m_core->mrb : m_core->mrf)) + 0x80000000;
		r &= ~__int128(0xffffffff);
	}
	else if (kind != 0)
	{
		bool const x_signed = op & 0x10, y_signed = op & 0x20;
		is_signed = x_signed || y_signed;
		__int128 const x = x_signed ? __int128(int32_t(REG(rx))) : __int128(UIREG(rx));
		__int128 const y = y_signed ? __int128(int32_t(REG(ry))) : __int128(UIREG(ry));
		__int128 p = x * y;
		if (frac)
			p *= 2;
		if (kind == 1)
		{
			if (dest == 1)
				throw emu_fatalerror("%s: compute: invalid multiplier operation %02X (%08X, %08X)", tag(), op, m_core->pc, opcode);
			r = p;
		}
		else
		{
			// Rn forms read MRF (dd=00) or MRB (01); MR forms read their own.
			__int128 const acc = int64_t(dest & 1 ? m_core->mrb : m_core->mrf);
			r = kind == 2 ? acc + p : acc - p;
		}
		if ((op & 1) && frac)
			r += 0x80000000;
	}
	else
	{
		throw emu_fatalerror("%s: compute: multiplier operation %02X not implemented ! (%08X, %08X)", tag(), op, m_core->pc, opcode);
	}

	uint32_t const out = frac ? uint32_t(uint64_t(r >> 32)) : uint32_t(uint64_t(r));

	CLEAR_MULTIPLIER_FLAGS();
	SET_FLAG_MN(out);
	bool overflow;
	if (frac)
		overflow = is_signed ? (r < __int128(INT64_MIN) || r > __int128(INT64_MAX)) : (r < 0 || (r >> 64) != 0);
	else
		overflow = is_signed ? (r < INT32_MIN || r > INT32_MAX) : (r < 0 || r > __int128(UINT32_MAX));
	if (overflow && (op & 0xf0) != 0x00)    // SAT clears MV
	{
		m_core->astat |= MV;
		m_core->stky |= MOS;
	}
	if (frac && uint32_t(uint64_t(r)) != 0)
	{
		int64_t const high = int64_t(r >> 32);
		if (high == 0 || (is_signed && high == -1))
			m_core->astat |= MU;
	}

	switch (dest)
	{
		case 0: case 1: REG(rn) = out; break;
		case 2: m_core->mrf = uint64_t(int64_t(r)); break;
		case 3: m_core->mrb = uint64_t(int64_t(r)); break;
	}
}

// Shifter operations missing from MAME, register (Ry) and immediate forms.
// shift is the signed shift count (Ry, or the 8-bit immediate); bit/len are
// the bit6/len6 fields.  The caller has cleared SZ, SV and SS.
void adsp21062_device::compute_shift_extra(int shiftop, int32_t shift, int bit, int len, int rn, int rx, uint32_t opcode)
{
	uint32_t const x = UIREG(rx);

	auto ashift = [&](uint32_t v) -> uint32_t {
		if (shift < 0)
			return uint32_t(int32_t(v) >> (shift > -32 ? -shift : 31));
		if (shift > 0)
			m_core->astat |= SV;
		return shift < 32 ? v << shift : 0;
	};
	auto deposit = [&](bool sign_extend) -> uint32_t {
		if (len == 0 || bit >= 32)
			return 0;
		uint32_t field = x & util::make_bitmask<uint32_t>(std::min(len, 32));
		if (sign_extend && bit + len <= 32 && len < 32 && BIT(field, len - 1))
			field |= ~util::make_bitmask<uint32_t>(len);
		return field << bit;
	};
	auto leading = [](uint32_t v) -> int {
		int n = 0;
		while (n < 32 && !(v & 0x80000000))
		{
			v <<= 1;
			n++;
		}
		return n;
	};

	switch (shiftop)
	{
		case 0x01:      // ASHIFT Rx BY Ry
			REG(rn) = ashift(x);
			SET_FLAG_SZ(REG(rn));
			break;

		case 0x09:      // Rn = Rn OR ASHIFT Rx BY Ry|data8
			REG(rn) = UIREG(rn) | ashift(x);
			SET_FLAG_SZ(REG(rn));
			break;

		case 0x11:      // FDEP Rx BY Ry
		case 0x13:      // FDEP Rx BY Ry (SE)
			REG(rn) = deposit(shiftop == 0x13);
			SET_FLAG_SZ(REG(rn));
			if (bit + len > 32)
				m_core->astat |= SV;
			break;

		case 0x19:      // Rn = Rn OR FDEP Rx BY Ry
		case 0x1b:      // Rn = Rn OR FDEP Rx BY Ry|bit6:len6 (SE)
			REG(rn) = UIREG(rn) | deposit(shiftop == 0x1b);
			SET_FLAG_SZ(REG(rn));
			if (bit + len > 32)
				m_core->astat |= SV;
			break;

		case 0x20:      // EXP Rx
		case 0x21:      // EXP Rx (EX)
		{
			bool const av = shiftop == 0x21 && (m_core->astat & AV);
			int32_t r;
			if (av)
				r = 1;
			else
				r = -(leading(int32_t(x) < 0 ? ~x : x) - 1);
			REG(rn) = r;
			SET_FLAG_SZ(r);
			if (bool(x & 0x80000000) != av)
				m_core->astat |= SS;
			break;
		}

		case 0x22:      // LEFTZ Rx
		case 0x23:      // LEFTO Rx
		{
			int const n = leading(shiftop == 0x22 ? x : ~x);
			REG(rn) = n;
			if (bool(x & 0x80000000) == (shiftop == 0x22))
				m_core->astat |= SZ;
			if (n == 32)
				m_core->astat |= SV;
			break;
		}

		case 0x32:      // BTGL Rx BY Ry
			if (shift >= 0 && shift < 32)
				REG(rn) = x ^ (1u << shift);
			else
			{
				REG(rn) = x;
				m_core->astat |= SV;
			}
			SET_FLAG_SZ(REG(rn));
			break;

		default:
			throw emu_fatalerror("%s: compute: shift operation %02X not implemented ! (%08X, %08X)", tag(), shiftop, m_core->pc, opcode);
	}
}
