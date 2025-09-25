#include "Channel.h"

Channel::Channel(int fd, FDevents events, handleFunc readFunc, handleFunc writeFunc, handleFunc destroyFunc, void* arg)
{
	m_fd = fd;
	m_events = (int)events;
	readCallback = readFunc;
	writeCallback = writeFunc;
	destroyCallback = destroyFunc;
	m_arg = arg;
}

void Channel::writeEventEnable(bool flag)
{
	if (flag)
	{
		m_events |= static_cast<int>(FDevents::WriteEvent);
	}
	else
	{
		m_events = m_events & ~static_cast<int>(FDevents::WriteEvent);
	}
}

bool Channel::isWriteEventEnable()
{
	return m_events & static_cast<int>(FDevents::WriteEvent);
}
