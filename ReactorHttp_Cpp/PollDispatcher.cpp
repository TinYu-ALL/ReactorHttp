#include "PollDispatcher.h"

PollDispatcher::PollDispatcher(EventLoop* evLoop) : Dispatcher(evLoop)
{
	m_maxfd = 0;
	m_fds = new struct pollfd[m_max];
	for (int i = 0; i < m_max; ++i)
	{
		m_fds[i].fd = -1;	//无效文件描述符
		m_fds[i].events = 0;
		m_fds[i].revents = 0;
	}
	m_name = "Poll";
}

PollDispatcher::~PollDispatcher()
{
	delete[]m_fds;
}

int PollDispatcher::add()
{
	int events = 0;
	if (m_channel->getEvents() & (int)FDevents::WriteEvent)
	{
		events |= POLLOUT;
	}
	if (m_channel->getEvents() & (int)FDevents::ReadEvent)
	{
		events |= POLLIN;
	}
	int i = 0;
	for (; i < m_max; ++i)
	{
		if (m_fds[i].fd == -1)
		{
			m_fds[i].fd = m_channel->getSocket();
			m_fds[i].events = events;
			m_maxfd = i > m_maxfd ? i : m_maxfd;
			break;
		}
	}
	if (i >= m_max)
	{
		return -1;
	}
	return 0;
}

int PollDispatcher::remove()
{
	int i = 0;
	for (; i < m_max; ++i)
	{
		if (m_fds[i].fd == m_channel->getSocket())
		{
			m_fds[i].fd = -1;
			m_fds[i].events = 0;
			m_fds[i].revents = 0;
			break;
		}
	}
	//删除连接
	//通过channel的回调销毁tcpconnection
	m_channel->destroyCallback(const_cast<void*>(m_channel->getArg()));
	if (i >= m_max)
	{
		return -1;
	}

	return 0;
}

int PollDispatcher::modify()
{
	int events = 0;
	if (m_channel->getEvents() & (int)FDevents::WriteEvent)
	{
		events |= POLLOUT;
	}
	if (m_channel->getEvents() & (int)FDevents::ReadEvent)
	{
		events |= POLLIN;
	}
	int i = 0;
	for (; i < m_max; ++i)
	{
		if (m_fds[i].fd == m_channel->getSocket())
		{
			m_fds[i].events = events;
			break;
		}
	}
	if (i >= m_max)
	{
		return -1;
	}
	return 0;
}

int PollDispatcher::dispatch(int timeOut)
{
	int num = poll(m_fds, m_maxfd + 1, timeOut * 1000);
	if (num == -1)
	{
		perror("poll pollDispatch");
		exit(0);
	}
	for (int i = 0; i <= m_maxfd; ++i)
	{
		if (m_fds[i].fd == -1)
		{
			continue;
		}
		if (m_fds[i].revents & POLLIN)		//数据可读
		{
			m_evLoop->activity(m_fds[i].fd, (int)FDevents::ReadEvent);
		}
		if (m_fds[i].revents & POLLOUT)		//数据可写
		{
			m_evLoop->activity(m_fds[i].fd, (int)FDevents::WriteEvent);
		}
	}
	return 0;
}
