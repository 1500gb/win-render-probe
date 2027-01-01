#pragma once

#if defined(_DEBUG)
#	include "char.h"
#	include "char_manager.h"
#	include "item.h"
#	include "item_manager.h"
#	include "building.h"
#endif

#include "entity.h"

enum ESectree
{
	SECTREE_SIZE = 6400,
	SECTREE_HALF_SIZE = 3200,
	CELL_SIZE = 50
};

typedef struct sectree_coord
{
	unsigned x : 16;
	unsigned y : 16;
} SECTREE_COORD;

typedef union sectreeid
{
	DWORD package;
	SECTREE_COORD coord;
} SECTREEID;

enum
{
	ATTR_BLOCK = (1 << 0),
	ATTR_WATER = (1 << 1),
	ATTR_BANPK = (1 << 2),
	ATTR_OBJECT = (1 << 7),
};

struct FCollectEntity
{
	void operator()(LPENTITY entity)
	{
#if defined(_DEBUG)
		// Consider removing sanity check after debug pass
		if (entity->IsType(ENTITY_CHARACTER))
		{
			LPCHARACTER character = (LPCHARACTER)entity;
			DWORD vid = character->GetVID();
			LPCHARACTER found = CHARACTER_MANAGER::instance().Find(vid);
			if (found == NULL || vid != found->GetVID())
			{
				sys_err("<Factor> Invalid character %p", get_pointer(character));
				return;
			}
		}
		else if (entity->IsType(ENTITY_ITEM))
		{
			LPITEM item = (LPITEM)entity;
			DWORD vid = item->GetVID();
			LPITEM found = ITEM_MANAGER::instance().FindByVID(vid);
			if (found == NULL || vid != found->GetVID())
			{
				sys_err("<Factor> Invalid item %p", get_pointer(item));
				return;
			}
		}
		else if (entity->IsType(ENTITY_OBJECT))
		{
			building::LPOBJECT object = (building::LPOBJECT)entity;
			DWORD vid = object->GetVID();
			building::LPOBJECT found = building::CManager::instance().FindObjectByVID(vid);
			if (found == NULL || vid != found->GetVID())
			{
				sys_err("<Factor> Invalid object %p", get_pointer(object));
				return;
			}
		}
		else
		{
			sys_err("<Factor> Invalid entity type %p", get_pointer(entity));
			return;
		}
#endif
		result.push_back(entity);
	}

	template<typename F>
	void ForEach(F& f)
	{
		ListType::iterator it = result.begin();
		for (; it != result.end(); ++it)
		{
			f(*it);
		}
	}

	typedef std::vector<LPENTITY> ListType;
	ListType result; // list collected
};

class CAttribute;

class SECTREE
{
public:
	friend class SECTREE_MANAGER;
	friend class SECTREE_MAP;

	template <class _Func> LPENTITY find_if(_Func& func) const
	{
		LPSECTREE_LIST::const_iterator it_tree = m_neighbor_list.begin();
		for (; it_tree != m_neighbor_list.end(); ++it_tree)
		{
			ENTITY_SET::const_iterator it_entity = (*it_tree)->m_set_entity.begin();
			for (; it_entity != (*it_tree)->m_set_entity.end(); ++it_entity)
			{
				if (func(*it_entity))
					return *it_entity;
			}
		}

		return NULL;
	}

	template <class _Func> void ForEachAround(_Func& func)
	{
		// <Factor> Using snapshot copy to avoid side-effects
		FCollectEntity collector;
		LPSECTREE_LIST::iterator it = m_neighbor_list.begin();
		for (; it != m_neighbor_list.end(); ++it)
		{
			(*it)->for_each_entity(collector);
		}
		collector.ForEach(func);
	}

	template <class _Func> void for_each_for_find_victim(_Func& func)
	{
		LPSECTREE_LIST::iterator it_tree = m_neighbor_list.begin();
		while (it_tree != m_neighbor_list.end())
		{
			// 첫번째를 찾으면 바로 리턴
			if ((*(it_tree++))->for_each_entity_for_find_victim(func))
				return;
		}
	}

	template <class _Func> bool for_each_entity_for_find_victim(_Func& func)
	{
		ENTITY_SET::iterator it = m_set_entity.begin();
		while (it != m_set_entity.end())
		{
			// 정상적으로 찾으면 바로 리턴
			if (func(*it++))
				return true;
		}
		return false;
	}

public:
	SECTREE();
	~SECTREE();

	void Initialize();
	void Destroy();

	SECTREEID GetID();

	bool InsertEntity(LPENTITY ent);
	void RemoveEntity(LPENTITY ent);

	void SetRegenEvent(LPEVENT event);
	bool Regen();

	void IncreasePC();
	void DecreasePC();

	void BindAttribute(CAttribute* pkAttribute);

	CAttribute* GetAttributePtr() { return m_pkAttribute; }

	DWORD GetAttribute(long x, long y);
	bool IsAttr(long x, long y, DWORD dwFlag);

	void CloneAttribute(LPSECTREE tree); // private map 처리시 사용

	int GetEventAttribute(long x, long y); // 20050313 현재는 사용하지 않음

	void SetAttribute(DWORD x, DWORD y, DWORD dwAttr);
	void RemoveAttribute(DWORD x, DWORD y, DWORD dwAttr);

private:
	template <class _Func> void for_each_entity(_Func& func)
	{
		ENTITY_SET::iterator it = m_set_entity.begin();
		for (; it != m_set_entity.end(); )
		{
			ENTITY_SET::iterator current = it++;
			LPENTITY ent = *current;

			if (ent == NULL || ent->GetSectree() != this)
			{
				sys_err("<Factor> SECTREE-ENTITY relationship mismatch");
				m_set_entity.erase(current);
			}
			else
			{
				func(ent);
			}
		}
	}

	SECTREEID m_id;
	ENTITY_SET m_set_entity;
	LPSECTREE_LIST m_neighbor_list;
	int m_iPCCount;
	bool isClone;

	CAttribute* m_pkAttribute;
};
