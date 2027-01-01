#if !defined(__INC_QUEUE_H__)
#define __INC_QUEUE_H__

//#define __USE_STD_PRIORITY_QUEUE__

#include "stable_priority_queue.h"

struct TQueueElement
{
	LPEVENT pvData;
	int iStartTime;
	int iKey;
	bool bCancel;
#if defined(__USE_STD_PRIORITY_QUEUE__)
	std::size_t uOrder;
#endif
};

class CEventQueue
{
public:
	struct FuncQueueComp
	{
		bool operator () (TQueueElement* left, TQueueElement* right) const
		{
			return (left->iKey > right->iKey)
#if defined(__USE_STD_PRIORITY_QUEUE__)
				|| (left->iKey == right->iKey && left->uOrder > right->uOrder)
#endif
				;
		}
	};

public:
	CEventQueue();
	~CEventQueue();

	TQueueElement* Enqueue(LPEVENT data, int duration, int pulse);
	TQueueElement* Dequeue();
	void Delete(TQueueElement* pElem);
	void Requeue(TQueueElement*, int iNewKey);
	int GetTopKey();
	int Size();

protected:
	void Destroy();

private:
#if defined(_USE_STD_PRIORITY_QUEUE__)
	// WARNING: This implementation favors performance over stability.
	// Elements with equal priority (same iKey) may not retain insertion order.
	// Stability is emulated using an additional `uOrder` field and a custom comparator.
	std::priority_queue<TQueueElement*, std::vector<TQueueElement*>, FuncQueueComp> m_pq_queue;
	std::size_t m_insert_order;
#else
	stable_priority_queue<TQueueElement*, std::vector<TQueueElement*>, FuncQueueComp> m_pq_queue;
#endif
};

#endif // __INC_QUEUE_H__
