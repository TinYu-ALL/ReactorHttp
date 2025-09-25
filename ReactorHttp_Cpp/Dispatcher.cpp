#include "Dispatcher.h"
#include "EpollDispatcher.h"
#include "PollDispatcher.h"
#include "SelectDispatcher.h"

Dispatcher::Dispatcher(EventLoop* evLoop) : m_evLoop(evLoop)
{
}

Dispatcher::~Dispatcher()
{
}

int Dispatcher::add()
{
	return 0;
}

int Dispatcher::remove()
{
	return 0;
}

int Dispatcher::modify()
{
	return 0;
}

int Dispatcher::dispatch(int timeOut)
{
	return 0;
}
