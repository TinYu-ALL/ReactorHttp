#pragma once
#include "EventLoop.h"
#include "ThreadPool.h"
using namespace std;

/*
启动服务器==>启动线程池-->创建并启动工作者线程-->启动子反应堆|--> |-->分发多路复用(检测fd)-->基于map找到对应channel的回调
		  ==>启动主反应堆									 |	  |^		
		  ==>添加任务(监听fd)								 |	  |^		
															 |-->处理链表任务(type类型fd)
*/

class TcpServer
{
public:
	TcpServer(unsigned short port, int threadNum);
	~TcpServer();
	void setListen();
	//启动Tcp服务器
	void run();
private:
	static int acceptConnection(void* arg);
private:
	EventLoop* m_mainLoop;
	ThreadPool* m_threadPool;
	int m_threadNum;
	int m_lfd;
	unsigned short m_port;
};
