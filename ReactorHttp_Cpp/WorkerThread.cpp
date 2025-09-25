#include "WorkerThread.h"
#include <stdio.h>

WorkerThread::WorkerThread(int index)
{
	m_name = "Thread-" + to_string(index);
	m_thread = nullptr;
	m_threadID = thread::id();
	m_evLoop = nullptr;
}

WorkerThread::~WorkerThread()
{
	if (m_thread != nullptr)
	{
		delete m_thread;
	}
}

void WorkerThread::run()
{
	//创建子线程
	m_thread = new thread(&WorkerThread::running,this);
	//阻塞主线程，让子线程的evloop初始化完成
	unique_lock<mutex> locker(m_mutex);
	//while (m_evLoop == nullptr)
	//{
	//	//释放锁并等待唤醒
	//	m_cond.wait(locker);
	//}
	m_cond.wait(locker, [&] { return m_evLoop != nullptr; });
}

void WorkerThread::running()
{
	m_mutex.lock();
	m_evLoop = new EventLoop(m_name);
	m_mutex.unlock();
	//通知主线程，解除主线程的阻塞
	m_cond.notify_one();
	m_evLoop->run();
}


