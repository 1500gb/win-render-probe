#ifndef _EL_SERVICEDEFS_H_
#define _EL_SERVICEDEFS_H_

#define _IMPROVED_PACKET_ENCRYPTION_
//#define __PERFORMANCE_CHECK__


// BUILD-FIX (mirror only): the pack module ported from the owsap client source reconstructs
// its XTEA keys from these masked seeds at run time (see EterBase/tea.cpp get_xtea_key and
// EterPackPolicy_CSHybridCrypt). Values are the ones the paired packs were built with; they
// match PackMakerLite.json (eter_pack_data_key / eter_pack_index_key) and the archive's own
// ServiceDefs.h.
namespace XTEAMask
{
	enum class EKeyType
	{
		XTEA_KEY,
		XTEA_SECURITY_KEY,
		XTEA_ITEM_PROTO_KEY,
		XTEA_MOB_PROTO_KEY
	};

	template <DWORD dwValue, DWORD dwMask>
	struct TMaskValue
	{
		static __forceinline DWORD Mask()
		{
			volatile DWORD vMask = dwMask;
			volatile DWORD vValue = dwValue ^ vMask;
			return vValue ^ vMask;
		}
	};
}

#define eter_pack_index_filename ".eix"
#define eter_pack_data_filename ".epk"
#define xtea_key_type XTEAMask::EKeyType

// XTEA_EIX Group
#define XTEA_EIX_SEED0 XTEAMask::TMaskValue<2609793303, 0x5C127D73>::Mask()
#define XTEA_EIX_SEED1 XTEAMask::TMaskValue<3836138094, 0x5841C654>::Mask()
#define XTEA_EIX_SEED2 XTEAMask::TMaskValue<1599375205, 0x4FB214FF>::Mask()
#define XTEA_EIX_SEED3 XTEAMask::TMaskValue<4195366414, 0x93CBDD33>::Mask()

// XTEA_EPK Group
#define XTEA_EPK_SEED0 XTEAMask::TMaskValue<876249522, 0x7C944750>::Mask()
#define XTEA_EPK_SEED1 XTEAMask::TMaskValue<3442243797, 0x11C50E52>::Mask()
#define XTEA_EPK_SEED2 XTEAMask::TMaskValue<2736654015, 0x2774031F>::Mask()
#define XTEA_EPK_SEED3 XTEAMask::TMaskValue<3425589023, 0x66AF98AB>::Mask()

// XTEA_ITEM_PROTO Group
#define XTEA_ITEM_PROTO_SEED0 XTEAMask::TMaskValue<173217, 0xAB8EE528>::Mask()
#define XTEA_ITEM_PROTO_SEED1 XTEAMask::TMaskValue<72619434, 0x7000B427>::Mask()
#define XTEA_ITEM_PROTO_SEED2 XTEAMask::TMaskValue<408587239, 0x3DFCDB0E>::Mask()
#define XTEA_ITEM_PROTO_SEED3 XTEAMask::TMaskValue<27973291, 0x0BBEB2B6>::Mask()

// XTEA_MOBPROTO Group
#define XTEA_MOBPROTO_SEED0 XTEAMask::TMaskValue<4813894, 0x89373C55>::Mask()
#define XTEA_MOBPROTO_SEED1 XTEAMask::TMaskValue<18955, 0xFE3627F5>::Mask()
#define XTEA_MOBPROTO_SEED2 XTEAMask::TMaskValue<552631, 0xD47D25BD>::Mask()
#define XTEA_MOBPROTO_SEED3 XTEAMask::TMaskValue<6822045, 0x5F133177>::Mask()

#endif //_EL_SERVICEDEFS_H_
