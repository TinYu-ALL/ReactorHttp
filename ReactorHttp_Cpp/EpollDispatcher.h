#pragma once
#include "Dispatcher.h"

class EpollDispatcher : public Dispatcher
{
public:
	EpollDispatcher(EventLoop* evLoop);
	~EpollDispatcher();
	//添加
	int add() override;
	//删除
	int remove() override;
	//修改
	int modify() override;
	//事件检测
	int dispatch(int timeOut = 2) override; //单位：s
private:
	int epollctl(int op);
private:
	const int m_maxNode = 520;
	int m_epfd;
	struct epoll_event* m_events;
}; 
