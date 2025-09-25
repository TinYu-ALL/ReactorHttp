#pragma once
#include "EventLoop.h"
#include "WorkerThread.h"
#include <vector>

class ThreadPool
{
public:
	ThreadPool(EventLoop* mainEvLoop,int num);
	~ThreadPool();
	//启动线程池
	void run();
	//取出线程池中某个线程的反应堆evLoop
	EventLoop* takeEvLoop();
private:
	//主线程的EventLoop
	EventLoop* m_mainLoop;
	bool m_isStart;
	int m_threadNum;
	int m_index;
	vector<WorkerThread*> m_threads;
};
