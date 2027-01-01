// BUILD-FIX (mirror only): xtea_key_type comes from ServiceDefs.h (XTEAMask seeds).
#include "ServiceDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

	/*
	* TEA is a 64-bit symmetric block cipher with a 128-bit key, developed
	* by David J. Wheeler and Roger M. Needham, and described in their
	* paper at <URL:http://www.cl.cam.ac.uk/ftp/users/djw3/tea.ps>.
	*
	* This implementation is based on their code in
	* <URL:http://www.cl.cam.ac.uk/ftp/users/djw3/xtea.ps>
	*/

#define TEA_KEY_LENGTH 16

	int tea_encrypt(unsigned long* dest, const unsigned long* src, xtea_key_type key_type, int size);
	int tea_decrypt(unsigned long* dest, const unsigned long* src, xtea_key_type key_type, int size);

// BUILD-DIAG (mirror only): expose the runtime-rebuilt XTEA key for tracing
	void tea_debug_key(xtea_key_type key_type, unsigned long* out_key);

	int old_tea_encrypt(unsigned long* dest, const unsigned long* src, const unsigned long* key, int size);
	int old_tea_decrypt(unsigned long* dest, const unsigned long* src, const unsigned long* key, int size);

#ifdef __cplusplus
};
#endif
