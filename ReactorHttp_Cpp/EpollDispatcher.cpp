#include "EpollDispatcher.h"
#include <sys/epoll.h>
#include <unistd.h>
#include "Log.h"

EpollDispatcher::EpollDispatcher(EventLoop* evLoop) : Dispatcher(evLoop)
{
	m_epfd = epoll_create(10);
	if (m_epfd == -1)
	{
		perror("epoll_create epollInit");
		exit(0);
	}
	m_events = new struct epoll_event[m_maxNode];
	m_name = "Epoll";
}

EpollDispatcher::~EpollDispatcher()
{
	close(m_epfd);
	delete[]m_events;
}

int EpollDispatcher::epollctl(int op)
{
	int events = 0;
	struct epoll_event ev;
	ev.data.fd = m_channel->getSocket();
	if (m_channel->getEvents() & (int)FDevents::ReadEvent)
	{
		events |= EPOLLIN;
	}
	if (m_channel->getEvents() & (int)FDevents::WriteEvent)
	{
		events |= EPOLLOUT;
	}
	ev.events = events;
	int ret = epoll_ctl(m_epfd, op, m_channel->getSocket(), &ev);
	return ret;
}

int EpollDispatcher::add()
{
	int ret = epollctl(EPOLL_CTL_ADD);
	if (ret == -1)
	{
		perror("epoll_ctl epollAdd");
		exit(0);
	}
	return ret;
}

int EpollDispatcher::remove()
{
	int ret = epollctl(EPOLL_CTL_DEL);
	if (ret == -1)
	{
		perror("epoll_ctl epollRemove");
		exit(0);
	}
	//通过channel的回调销毁tcpconnection
	m_channel->destroyCallback(const_cast<void*>(m_channel->getArg()));
	return ret;
}

int EpollDispatcher::modify()
{
	int ret = epollctl(EPOLL_CTL_MOD);
	if (ret == -1)
	{
		perror("epoll_ctl epollModify");
		exit(0);
	}
	return ret;
}

int EpollDispatcher::dispatch(int timeOut)
{
	int num = epoll_wait(m_epfd, m_events, m_maxNode, timeOut * 1000);
	if (num == -1)
	{
		perror("epoll_wait epollDispatch");
		exit(0);
	}
	for (int i = 0; i < num; ++i)
	{
		int fd = m_events[i].data.fd;
		int events = m_events[i].events;
		if (events & EPOLLERR || events & EPOLLHUP)
		{
			//错误或断开连接 删除fd
			continue;
		}
		if (events & EPOLLIN)	//数据可读
		{
			m_evLoop->activity(fd, (int)FDevents::ReadEvent);
		}
		if (events & EPOLLOUT)	//数据可写
		{
			m_evLoop->activity(fd, (int)FDevents::WriteEvent);
		}
	}
	return 0;
}
