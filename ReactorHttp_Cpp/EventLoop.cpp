#include "EventLoop.h"
#include "EpollDispatcher.h"
#include "PollDispatcher.h"
#include "SelectDispatcher.h"
#include <assert.h>
#include <unistd.h>
#include <string.h>

EventLoop::EventLoop() : EventLoop(string())
{
}

EventLoop::EventLoop(const string threadName)
{
    m_isQuit = true;
    m_dispatcher = new SelectDispatcher(this);
    m_channelMap.clear();
    m_threadID = this_thread::get_id();
    m_threadName = threadName == string() ? "MainThread" : threadName;
    int ret = socketpair(AF_UNIX, SOCK_STREAM, 0, m_socketPair);
    if (ret == -1)
    {
        perror("socketpair");
        exit(0);
    }
    //插入卧底，以便唤醒阻塞的线程
    //指定规则：socketPair[0]发送数据，socketPair[1]接收数据
#ifndef Func_Bind_True
    Channel* channel = new Channel(m_socketPair[1], FDevents::ReadEvent,
        readLocalMsg, nullptr, nullptr, this);
#else
    auto obj = std::bind(&EventLoop::readMsg, this);
    Channel* channel = new Channel(m_socketPair[1], FDevents::ReadEvent,
        obj, nullptr, nullptr, this);
#endif
    //将channel添加到任务队列
    addTask(ElemType::ADD, channel);
}

EventLoop::~EventLoop()
{
}

int EventLoop::run()
{
    if (m_threadID != this_thread::get_id())
    {
        return -1;
    }
    m_isQuit = false;
    while (!m_isQuit)
    {
        //检测fd
        m_dispatcher->dispatch();    //超时时长 2s
        //处理链表任务（type增删改fd）
        handleTask();
    }
    return 0;
}

int EventLoop::activity(int fd, int event)
{
    if (fd < 0)
    {
        return -1;
    }
    Channel* channel = m_channelMap[fd];
    assert(channel->getSocket() == fd);
    if (event & (int)FDevents::ReadEvent && channel->readCallback)
    {
        channel->readCallback(const_cast<void*>(channel->getArg()));
    }
    if (event & (int)FDevents::WriteEvent && channel->writeCallback)
    {
        channel->writeCallback(const_cast<void*>(channel->getArg()));
    }
    return 0;
}

int EventLoop::addTask(ElemType type, Channel* channel)
{
    m_mutex.lock();
    ChannelElement* node = new ChannelElement;
    node->type = type;
    node->channel = channel;
    m_taskQ.push(node);
    m_mutex.unlock();
    //处理节点
    //判断当前线程是主线程还是子线程      
    if (m_threadID == this_thread::get_id())
    {
        //子线程   或者主线程自己处理监听任务
        handleTask();
    }
    else
    {
        //主线程
        //子线程： 1.工作 2.阻塞
        //子线程有可能阻塞在epoll等函数里，通过写数据解除子线程的阻塞，再次循环(eventLoopRun里面)
        taskWalkUp();
    }
    return 0;
}

int EventLoop::handleTask()
{
    while (!m_taskQ.empty())
    {
        //取出节点
        m_mutex.lock();
        ChannelElement* node = m_taskQ.front();
        m_taskQ.pop();
        m_mutex.unlock();

        Channel* channel = node->channel;
        if (node->type == ElemType::ADD)
        {
            //处理添加任务
            add(channel);
        }
        else if (node->type == ElemType::DELETE)
        {
            //处理删除任务（删除检测）
            remove(channel);
        }
        else if (node->type == ElemType::MODIFY)
        {
            //处理修改任务
            modify(channel);
        }
        delete node;
    }
    return 0;
}

int EventLoop::freeChannel(Channel* channel)
{
    //删除映射关系
   auto it =  m_channelMap.find(channel->getSocket());
   if (it != m_channelMap.end())
   {
       m_channelMap.erase(it);
       close(channel->getSocket());
       delete channel;
   }
    return 0;
}

int EventLoop::add(Channel* channel)
{
    int fd = channel->getSocket();
    //判断map里面是不是有这个fd
    if (m_channelMap.find(fd) == m_channelMap.end())
    {
        //1.添加到map映射里面
        m_channelMap.insert(make_pair(fd, channel));
        //2.添加到dispatch里面检测fd
        m_dispatcher->setChannel(channel);
        int ret = m_dispatcher->add();
        return ret;
    }
    return -1;
}

int EventLoop::remove(Channel* channel)
{
    //因为添加的时候加到了map里面
    int fd = channel->getSocket();
    if (m_channelMap.find(fd) == m_channelMap.end())
    {
        //不在映射里面所以 不属于dispatch检测的fd（因为添加fd检测的时候也加到了map里面）
        return -1;
    }
    //删除fd的检测
    m_dispatcher->setChannel(channel);
    int ret = m_dispatcher->remove();
    return ret;
}

int EventLoop::modify(Channel* channel)
{
    int fd = channel->getSocket();
    if (m_channelMap.find(fd) == m_channelMap.end())
    {
        //不在映射里面所以 不属于dispatch检测的fd（因为添加fd检测的时候也加到了map里面）
        return -1;
    }
    m_dispatcher->setChannel(channel);
    int ret = m_dispatcher->modify();
    return ret;
}

void EventLoop::taskWalkUp()
{
    const char* msg = "TinYu";
    write(m_socketPair[0], msg, strlen(msg));
}

#ifndef Func_Bind_True
int EventLoop::readLocalMsg(void* arg)
{
    struct EventLoop* evLoop = static_cast<EventLoop*>(arg);
    char buf[256];
    read(evLoop->m_socketPair[1], buf, sizeof(buf));
    return 0;
}
#else
int EventLoop::readMsg()
{
    char buf[256];
    read(m_socketPair[1], buf, sizeof(buf));
    return 0;
}
#endif