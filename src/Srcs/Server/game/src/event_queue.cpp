/**
* Filename: queue.c
* Description: Å¥ Ã³¸®
*
* Author: ±èÇÑÁÖ (aka. ºñ¿±, Cronan), ¼Û¿µÁø (aka. myevan, ºøÀÚ·ç)
**/

#include "stdafx.h"
#include "event_queue.h"

CEventQueue::CEventQueue()
#if defined(__USE_STD_PRIORITY_QUEUE__)
	: m_insert_order(0)
#endif
{
}

CEventQueue::~CEventQueue()
{
	Destroy();
}

void CEventQueue::Destroy()
{
	while (!m_pq_queue.empty())
	{
		TQueueElement* pElem = m_pq_queue.top();
		m_pq_queue.pop();

		Delete(pElem);
	}
}

TQueueElement* CEventQueue::Enqueue(LPEVENT pvData, int duration, int pulse)
{
	TQueueElement* pElem = M2_NEW TQueueElement;

	pElem->pvData = pvData;
	pElem->iStartTime = pulse;
	pElem->iKey = duration + pulse;
	pElem->bCancel = false;
#if defined(__USE_STD_PRIORITY_QUEUE__)
	pElem->uOrder = m_insert_order++;
#endif

	m_pq_queue.push(pElem);
	return pElem;
}

TQueueElement* CEventQueue::Dequeue()
{
	if (m_pq_queue.empty())
		return NULL;

	TQueueElement* pElem = m_pq_queue.top();
	m_pq_queue.pop();
	return pElem;
}

void CEventQueue::Delete(TQueueElement* pElem)
{
	M2_DELETE(pElem);
}

#if defined(__USE_STD_PRIORITY_QUEUE__)
void CEventQueue::Requeue(TQueueElement* pElem, int iNewKey)
{
	pElem->iKey = iNewKey;
	pElem->uOrder = m_insert_order++;
	m_pq_queue.push(pElem);
}
#endif

int CEventQueue::GetTopKey()
{
	if (m_pq_queue.empty())
		return INT_MAX;

	return m_pq_queue.top()->iKey;
}

int CEventQueue::Size()
{
	return static_cast<int>(m_pq_queue.size());
}
