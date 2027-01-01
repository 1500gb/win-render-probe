/**
* Filename: StatusEffectManager.h
* Author: Owsap
* Description: Status Effect Shower (Target Affect Shower)
**/

#pragma once

#if defined(ENABLE_STATUS_EFFECT_SHOWER)
#include "PythonNetworkStream.h"

template <typename Container, typename T>
inline bool Contains(const Container& c, const T& key)
{
	return std::find(std::begin(c), std::end(c), key) != std::end(c);
}

class CStatusEffectManager : public CSingleton<CStatusEffectManager>
{
public:
	enum EStatusEffectTypeAffectType
	{
		STATUS_EFFECT_TYPE_AFFECT_TYPE,
		STATUS_EFFECT_TYPE_AFFECT_FLAG
	};

	CStatusEffectManager();
	~CStatusEffectManager();

	void SetStatusEffectShowerHandler(PyObject* poHandler);
	bool IsUsingAffectFlagBit(DWORD dwKey) const;
	bool RecvPacket(CNetworkStream& rkStream);
	void RemoveAffect(DWORD dwKey);

private:
	void __AddAffect(PyObject* poHandler,
		int status_effect_type,
		bool is_buff,
		DWORD affect_type,
		POINT_TYPE point_type,
		POINT_VALUE point_value,
		DWORD duration,
		DWORD flag);

protected:
	PyObject* m_poHandler;
};
#endif
