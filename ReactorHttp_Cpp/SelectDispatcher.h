#pragma once
#include "Dispatcher.h"
#include <sys/select.h>

class SelectDispatcher : public Dispatcher
{
public:
	SelectDispatcher(EventLoop* evLoop);
	~SelectDispatcher();
	//添加
	int add() override;
	//删除
	int remove() override;
	//修改
	int modify() override;
	//事件检测
	int dispatch(int timeOut = 2) override; //单位：s
private:
	void setFdSet();
	void clearFdSet();
private:
	const int m_max = 1024;
	fd_set m_readset;
	fd_set m_writeset;
};
