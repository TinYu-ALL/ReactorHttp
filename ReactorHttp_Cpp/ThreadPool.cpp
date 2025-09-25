#include "ThreadPool.h"
#include <assert.h>
using namespace std;

ThreadPool::ThreadPool(EventLoop* mainEvLoop, int num) :m_index(0)
{
    m_mainLoop = mainEvLoop;
    m_isStart = false;
    m_threadNum = num;
    m_threads.clear();
}

ThreadPool::~ThreadPool()
{
    for (auto it : m_threads)
    {
        delete it;
    }
}

void ThreadPool::run()
{
    assert(!m_isStart);
    //只能主线程操作
    if (m_mainLoop->getThreadID() != this_thread::get_id())
    {
        exit(0);
    }
    m_isStart = true;
    if (m_threadNum > 0)
    {
        for (int i = 0; i < m_threadNum; ++i)
        {
            WorkerThread* work = new WorkerThread(i);
            work->run();
            m_threads.push_back(work);
        }
    }
}

EventLoop* ThreadPool::takeEvLoop()
{
    assert(m_isStart);
    //只能主线程操作
    if (m_mainLoop->getThreadID() != this_thread::get_id())
    {
        exit(0);
    }
    //取出一个反应堆模型
    EventLoop* loop = m_mainLoop;
    if (m_threadNum > 0)
    {
        loop = m_threads[m_index]->getEventLoop();
        m_index = (m_index + 1) % m_threadNum;
    }
    return loop;
}
