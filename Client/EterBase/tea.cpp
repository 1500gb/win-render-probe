/*
* Filename: tea.cpp
* Description: TEA 암호화 모듈
*
* Author: 김한주 (aka. 비엽, Cronan), 송영진 (aka. myevan, 빗자루)
*/

#include "StdAfx.h"
#include "tea.h"
#include <memory.h>

/*
* TEA Encryption Module Instruction
* Edited by 김한주 aka. 비엽, Cronan
*
* void tea_code(const unsigned long sz, const unsigned long sy, const unsigned long *key, unsigned long *dest)
* void tea_decode(const unsigned long sz, const unsigned long sy, const unsigned long *key, unsigned long *dest)
* 8바이트를 암호/복호화 할때 사용된다. key 는 16 바이트여야 한다.
* sz, sy 는 8바이트의 역순으로 대입한다.
*
* int tea_decrypt(unsigned long *dest, const unsigned long *src, const unsigned long *key, int size);
* int tea_encrypt(unsigned long *dest, const unsigned long *src, const unsigned long *key, int size);
* 한꺼번에 8 바이트 이상을 암호/복호화 할때 사용한다. 만약 size 가
* 8의 배수가 아니면 8의 배수로 크기를 "늘려서" 암호화 한다.
*
* ex. tea_code(pdwSrc[1], pdwSrc[0], pdwKey, pdwDest);
* tea_decrypt(pdwDest, pdwSrc, pdwKey, nSize);
*
* * Updated by Owsap
*
* void tea_code(const unsigned long sz, const unsigned long sy, xtea_key_type key_type, unsigned long* dest)
* Internal key selection using enum(key_type). Eliminates the need to pass key arrays manually.
*
* __forceinline void get_xtea_key(xtea_key_type key_type, unsigned long* out_key)
* Reconstructs keys at runtime via XOR math using the TMaskValue template.
* __forceinline is used to hinder binary analysis and prevent static key leakage.
*/

#define TEA_ROUND 32 // 32 를 권장하며, 높을 수록 결과가 난해해 진다.
#define DELTA 0x9E3779B9 // DELTA 값 바꾸지 말것.

// Reconstructs XTEA keys at runtime using volatile XOR masking.
__forceinline void get_xtea_key(xtea_key_type key_type, unsigned long* out_key)
{
	switch (key_type)
	{
		case xtea_key_type::XTEA_KEY:
		{
			out_key[0] = XTEA_EIX_SEED0;
			out_key[1] = XTEA_EIX_SEED1;
			out_key[2] = XTEA_EIX_SEED2;
			out_key[3] = XTEA_EIX_SEED3;
		}
		break;

		case xtea_key_type::XTEA_SECURITY_KEY:
		{
			out_key[0] = XTEA_EPK_SEED0;
			out_key[1] = XTEA_EPK_SEED1;
			out_key[2] = XTEA_EPK_SEED2;
			out_key[3] = XTEA_EPK_SEED3;
		}
		break;

		case xtea_key_type::XTEA_ITEM_PROTO_KEY:
		{
			out_key[0] = XTEA_ITEM_PROTO_SEED0;
			out_key[1] = XTEA_ITEM_PROTO_SEED1;
			out_key[2] = XTEA_ITEM_PROTO_SEED2;
			out_key[3] = XTEA_ITEM_PROTO_SEED3;
		}
		break;

		case xtea_key_type::XTEA_MOB_PROTO_KEY:
		{
			out_key[0] = XTEA_MOBPROTO_SEED0;
			out_key[1] = XTEA_MOBPROTO_SEED1;
			out_key[2] = XTEA_MOBPROTO_SEED2;
			out_key[3] = XTEA_MOBPROTO_SEED3;
		}
		break;

		// Security Fallback: If a debugger is attached via TMaskValue check,
		// or an invalid type is passed, the buffer is filled with 0xCC (junk).
		default:
			memset(out_key, 0xCC, 16);
			break;
	}
}

void tea_debug_key(xtea_key_type key_type, unsigned long* out_key)
{
	get_xtea_key(key_type, out_key);
}

void tea_code(const unsigned long sz, const unsigned long sy, xtea_key_type key_type, unsigned long* dest)
{
	unsigned long y = sy, z = sz, sum = 0;
	unsigned long n = TEA_ROUND;

	unsigned long key[4];
	get_xtea_key(key_type, key);

	while (n-- > 0)
	{
		y += ((z << 4 ^ z >> 5) + z) ^ (sum + key[sum & 3]);
		sum += DELTA;
		z += ((y << 4 ^ y >> 5) + y) ^ (sum + key[sum >> 11 & 3]);
	}

	*(dest++) = y;
	*dest = z;

	SecureZeroMemory(key, sizeof(key));
}

void tea_decode(const unsigned long sz, const unsigned long sy, xtea_key_type key_type, unsigned long* dest)
{
#pragma warning(disable:4307)
	unsigned long y = sy, z = sz, sum = DELTA * TEA_ROUND;
#pragma warning(default:4307)

	unsigned long n = TEA_ROUND;

	unsigned long key[4];
	get_xtea_key(key_type, key);

	while (n-- > 0)
	{
		z -= ((y << 4 ^ y >> 5) + y) ^ (sum + key[sum >> 11 & 3]);
		sum -= DELTA;
		y -= ((z << 4 ^ z >> 5) + z) ^ (sum + key[sum & 3]);
	}

	*(dest++) = y;
	*dest = z;

	SecureZeroMemory(key, sizeof(key));
}

int tea_encrypt(unsigned long* dest, const unsigned long* src, xtea_key_type key_type, int size)
{
	int i;
	int resize;

	if (size % 8 != 0)
	{
		resize = size + 8 - (size % 8);
		memset((char*)src + size, 0, resize - size);
	}
	else
		resize = size;

	for (i = 0; i < resize >> 3; i++, dest += 2, src += 2)
		tea_code(*(src + 1), *src, key_type, dest);

	return (resize);
}

int tea_decrypt(unsigned long* dest, const unsigned long* src, xtea_key_type key_type, int size)
{
	int i;
	int resize;

	if (size % 8 != 0)
		resize = size + 8 - (size % 8);
	else
		resize = size;

	for (i = 0; i < resize >> 3; i++, dest += 2, src += 2)
		tea_decode(*(src + 1), *src, key_type, dest);

	return (resize);
}

void old_tea_code(const unsigned long sz, const unsigned long sy, const unsigned long* key, unsigned long* dest)
{
	unsigned long y = sy, z = sz, sum = 0;
	unsigned long n = TEA_ROUND;

	while (n-- > 0)
	{
		y += ((z << 4 ^ z >> 5) + z) ^ (sum + key[sum & 3]);
		sum += DELTA;
		z += ((y << 4 ^ y >> 5) + y) ^ (sum + key[sum >> 11 & 3]);
	}

	*(dest++) = y;
	*dest = z;
}

void old_tea_decode(const unsigned long sz, const unsigned long sy, const unsigned long* key, unsigned long* dest)
{
#pragma warning(disable:4307)
	unsigned long y = sy, z = sz, sum = DELTA * TEA_ROUND;
#pragma warning(default:4307)

	unsigned long n = TEA_ROUND;

	while (n-- > 0)
	{
		z -= ((y << 4 ^ y >> 5) + y) ^ (sum + key[sum >> 11 & 3]);
		sum -= DELTA;
		y -= ((z << 4 ^ z >> 5) + z) ^ (sum + key[sum & 3]);
	}

	*(dest++) = y;
	*dest = z;
}

int old_tea_encrypt(unsigned long* dest, const unsigned long* src, const unsigned long* key, int size)
{
	int i;
	int resize;

	if (size % 8 != 0)
	{
		resize = size + 8 - (size % 8);
		memset((char*)src + size, 0, resize - size);
	}
	else
		resize = size;

	for (i = 0; i < resize >> 3; i++, dest += 2, src += 2)
		old_tea_code(*(src + 1), *src, key, dest);

	return (resize);
}

int old_tea_decrypt(unsigned long* dest, const unsigned long* src, const unsigned long* key, int size)
{
	int i;
	int resize;

	if (size % 8 != 0)
		resize = size + 8 - (size % 8);
	else
		resize = size;

	for (i = 0; i < resize >> 3; i++, dest += 2, src += 2)
		old_tea_decode(*(src + 1), *src, key, dest);

	return (resize);
}
