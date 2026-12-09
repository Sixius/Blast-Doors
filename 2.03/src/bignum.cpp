// bignum.cpp - 96-bit unsigned numbers for the registration key check (0x401000-0x40180f).
//
// A BigNum is three dwords, worked on as six 16-bit limbs, low limb first. All arithmetic
// wraps at 96 bits. Only CheckRegkey (settings.cpp) uses it.

#include <string.h>
#include "blast.h"

static const char s_szHexDigits[] = "0123456789abcdefABCDEF";     // 0x450310

// 0x401000  reads "0x..." hex. Needs more than two characters and the "0x"; else unchanged.
// Stops quietly at the first character that is not a hex digit.
void BigNum::FromHex(const char* s)
{
    if ((int)strlen(s) > 2 && s[0] == '0' && s[1] == 'x') {
        const char* p = s + 2;
        d[0] = d[1] = d[2] = 0;
        while (*p != 0) {
            int v = 0;
            while (v < 22 && s_szHexDigits[v] != *p)
                v++;
            if (v == 22)
                return;
            if (v > 15)
                v -= 6;
            *this = Shl(4).Add(BigNum(v));
            p++;
        }
    }
}

// 0x4010d0
BigNum BigNum::Add(const BigNum& o) const
{
    BigNum r(0);
    const WORD* a = (const WORD*)d;
    const WORD* b = (const WORD*)o.d;
    WORD* out = (WORD*)r.d;
    DWORD carry = 0;
    for (int i = 0; i < 6; i++) {
        carry = a[i] + carry + b[i];
        out[i] = (WORD)carry;
        carry >>= 16;
    }
    return r;
}

// 0x401140  this + ~o + 1
BigNum BigNum::Sub(const BigNum& o) const
{
    BigNum r(0);
    const WORD* a = (const WORD*)d;
    const WORD* b = (const WORD*)o.d;
    WORD* out = (WORD*)r.d;
    DWORD carry = 1;
    for (int i = 0; i < 6; i++) {
        carry = a[i] + (DWORD)(WORD)~b[i] + carry;
        out[i] = (WORD)carry;
        carry >>= 16;
    }
    return r;
}

// 0x4011c0  the low 96 bits of the product
BigNum BigNum::Mul(const BigNum& o) const
{
    BigNum r(0);
    const WORD* a = (const WORD*)d;
    const WORD* b = (const WORD*)o.d;
    WORD* out = (WORD*)r.d;
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 6; j++) {
            int k = i + j;
            for (DWORD x = (DWORD)b[j] * a[i]; k < 6 && x != 0; k++) {
                WORD old = out[k];
                out[k] = (WORD)(x + old);
                x = (x + old) >> 16;
            }
        }
    }
    return r;
}

// 0x401290  shifted left n bits (0-95)
// QUIRK: the original ORs limbs past the sixth into the stack beyond its 16-byte result for
// large shifts; here they go into a spare buffer and are dropped.
BigNum BigNum::Shl(int n) const
{
    WORD out[16];
    memset(out, 0, sizeof(out));
    const WORD* a = (const WORD*)d;
    int k = n / 16;
    for (int i = 0; i < 6; i++, k++) {
        if (k > -2) {
            DWORD x = (DWORD)a[i] << (n % 16);
            out[k] |= (WORD)x;
            if (k < 5)
                out[k + 1] |= (WORD)(x >> 16);
        }
    }
    BigNum r(0);
    memcpy(r.d, out, 12);
    return r;
}

// 0x401340
bool BigNum::Equal(const BigNum& o) const
{
    for (int i = 2; i >= 0; i--)
        if (d[i] != o.d[i])
            return false;
    return true;
}

// 0x401370  this > o
bool BigNum::Greater(const BigNum& o) const
{
    for (int i = 2; i >= 0; i--) {
        if (o.d[i] < d[i])
            return true;
        if (d[i] < o.d[i])
            return false;
    }
    return false;
}

// 0x4013b0  this >= o
bool BigNum::GreaterEq(const BigNum& o) const
{
    for (int i = 2; i >= 0; i--) {
        if (o.d[i] < d[i])
            return true;
        if (d[i] < o.d[i])
            return false;
    }
    return true;
}

// 0x4013f0  this < n; false for a negative n
bool BigNum::LessThan(int n) const
{
    if (n < 0)
        return false;
    if (d[2] != 0 || d[1] != 0)
        return false;
    return d[0] < (DWORD)n;
}

// 0x401430  this mod m
BigNum BigNum::Mod(const BigNum& m) const
{
    if (m.Greater(*this))
        return *this;
    BigNum q = Div(m);
    return Sub(m.Mul(q));
}

// 0x401520  this / m by shift and subtract
// QUIRK: 0 whenever the top bit of this is set.
BigNum BigNum::Div(const BigNum& m) const
{
    BigNum rem = *this;
    DWORD q[3] = { 0, 0, 0 };
    if (m.Greater(rem) || (d[2] & 0x80000000) != 0)
        return BigNum(0);
    int i = 0;
    while (i < 96) {
        if (m.Shl(i).Greater(rem))
            break;
        i++;
    }
    while (--i >= 0) {
        BigNum s = m.Shl(i);
        if (rem.GreaterEq(s)) {
            rem = rem.Sub(s);
            q[i / 32] |= 1u << (i % 32);
        }
    }
    BigNum r(0);
    memcpy(r.d, q, 12);
    return r;
}

// 0x4016b0  the number of bits up to the highest one (0 for zero)
int BigNum::BitLength(void) const
{
    for (int i = 2; i >= 0; i--)
        for (int b = 31; b >= 0; b--)
            if (d[i] & (1u << b))
                return i * 32 + 1 + b;
    return 0;
}

// 0x4016f0  bit i (0-95; false outside)
bool BigNum::Bit(int i) const
{
    if (i < 0 || i > 95)
        return false;
    return (d[i / 32] & (1u << (i % 32))) != 0;
}

// 0x401730  base^e mod m, high bit first (one spare squaring of 1 at the top)
BigNum ModPow(BigNum base, BigNum e, BigNum m)
{
    BigNum r(1);
    for (int i = e.BitLength(); i >= 0; i--) {
        r = r.Mul(r).Mod(m);
        if (e.Bit(i))
            r = r.Mul(base).Mod(m);
    }
    return r;
}
