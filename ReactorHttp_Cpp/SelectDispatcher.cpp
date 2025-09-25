#include "SelectDispatcher.h"


SelectDispatcher::SelectDispatcher(EventLoop* evLoop) : Dispatcher(evLoop)
{
	FD_ZERO(&m_readset);
	FD_ZERO(&m_writeset);
	m_name = "Select";
}

SelectDispatcher::~SelectDispatcher()
{
}

int SelectDispatcher::add()
{
	if (m_channel->getSocket() >= m_max)
	{
		return -1;
	}
	setFdSet();
	return 0;
}

int SelectDispatcher::remove()
{
	clearFdSet();
	//通过channel的回调销毁tcpconnection
	m_channel->destroyCallback(const_cast<void*>(m_channel->getArg()));
	return 0;
}

int SelectDispatcher::modify()
{
	// 写事件
	if (m_channel->getEvents() & (int)FDevents::WriteEvent) {
		FD_SET(m_channel->getSocket(), &m_writeset);
	}
	else {
		FD_CLR(m_channel->getSocket(), &m_writeset);
	}
	// 读事件
	if (m_channel->getEvents() & (int)FDevents::ReadEvent) {
		FD_SET(m_channel->getSocket(), &m_readset);
	}
	else {
		FD_CLR(m_channel->getSocket(), &m_readset);
	}
	return 0;
}

int SelectDispatcher::dispatch(int timeOut)
{
	struct timeval time;
	time.tv_sec = timeOut;
	time.tv_usec = 0;
	//防止更改原先的文件描述符的数量，做一个备份
	fd_set rdtemp = m_readset;
	fd_set wrtemp = m_writeset;
	int num = select(m_max, &rdtemp, &wrtemp, NULL, &time);
	if (num == -1)
	{
		perror("select selectDispatch");
		exit(0);
	}
	for (int i = 0; i < m_max; ++i)
	{
		if (FD_ISSET(i, &rdtemp))		//数据可读
		{
			m_evLoop->activity(i, (int)FDevents::ReadEvent);
		}
		if (FD_ISSET(i, &wrtemp))		//数据可写
		{
			m_evLoop->activity(i, (int)FDevents::WriteEvent);
		}
	}
	return 0;
}

void SelectDispatcher::setFdSet()
{
	if (m_channel->getEvents() & (int)FDevents::WriteEvent)
	{
		FD_SET(m_channel->getSocket(), &m_writeset);
	}
	if (m_channel->getEvents() & (int)FDevents::ReadEvent)
	{
		FD_SET(m_channel->getSocket(), &m_readset);
	}

}

void SelectDispatcher::clearFdSet()
{
	if (m_channel->getEvents() & (int)FDevents::WriteEvent)
	{
		FD_CLR(m_channel->getSocket(), &m_writeset);
	}
	if (m_channel->getEvents() & (int)FDevents::ReadEvent)
	{
		FD_CLR(m_channel->getSocket(), &m_readset);
	}
}
