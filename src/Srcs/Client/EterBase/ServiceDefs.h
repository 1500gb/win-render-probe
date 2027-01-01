#ifndef __INC_SERVICE_DEFS_H__
#define __INC_SERVICE_DEFS_H__

//#define __PERFORMANCE_CHECKER__ // Performance Checker
//#define __IMPROVED_PACKET_ENCRYPTION__ // Improved Packet Encryption
//#define __SEND_SEQUENCE__ // Sequence Matching
//#define __PACKET_DUMP__
//#define __DOUBLE_RECV_BUFFER__ // Increase Recvieve Buffer Size
//#define __QUADTREE_TERRAIN__ // Quadtree Terrain
#define __VERTEX_BUFFER_PERFORMANCE__ // TextTail Vertex Buffer Performance
#define __ANI_IMAGE_PERFORMANCE__ // Image Animation Performance
#define __STATE_MANAGER_DEVICE_FIX__ // State Manager (Lost Device) Fix
#define __SYSERR_RENEWAL__ // Syserr Renewal
//#define __MOVIE_MODE__ // Movie Mode
#define __HIT_RANGE_RENEWAL__ // Hit Range Renewal
#define __SKILL_SCRIPT_RENEWAL__ // Skill Script Renewal
#define __RENDER_TARGET_VIEW_PORT_FIX__ // Render Target ViewPort Fix
#define __DISABLE_BOSS_PUSHBACK__ // Disable Boss Pushback
#define __EFFECT_FRAME_UPDATE_OPTIMIZATION__ // Frame Update Optimization
#define __PY_SECURE_EXEC_MEM_FILE__ // Securely execute a Python file.
#define __FONT_TEXTURE_FIX__ // Adds padding to prevent random dots in font textures.
#define __FOG_LEVEL__ // Fog Level
#define __GRN_WORLDPOSE_PTR_CRASH_FIX__ // Granny WorldPose Pointer Crash Fix
#if defined(_DEBUG)
//#	define __IMGUI__ // Immediate Mode GUI
#endif

///////////////////////////////////////////////////////////////////////////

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
#if defined(_CYTHON)
			if (IsDebuggerPresent())
				return 0xBAADF00D;
#endif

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

#endif // __INC_SERVICE_DEFS_H__
