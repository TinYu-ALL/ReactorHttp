#pragma once
#include <condition_variable>
#include "EventLoop.h"
using namespace std;

class WorkerThread
{
public:
	WorkerThread(int index);
	~WorkerThread();
	//启动子线程
	void run();
	inline EventLoop* getEventLoop()
	{
		return m_evLoop;
	}
private:
	void running();
private:
	thread* m_thread;
	thread::id m_threadID;
	string m_name;
	mutex m_mutex;
	condition_variable m_cond;
	EventLoop* m_evLoop;
};
