#pragma once
#include "Dispatcher.h"
#include <poll.h>

class PollDispatcher : public Dispatcher
{
public:
	PollDispatcher(EventLoop* evLoop);
	~PollDispatcher();
	//添加
	int add() override;
	//删除
	int remove() override;
	//修改
	int modify() override;
	//事件检测
	int dispatch(int timeOut = 2) override; //单位：s
private:
	const int m_max = 1024;
	int m_maxfd;	//右边界（按fds的下标）
	struct pollfd* m_fds;
};
