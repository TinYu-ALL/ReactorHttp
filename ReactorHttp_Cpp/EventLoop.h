#pragma once
#include "Dispatcher.h"
#include <thread>
#include <sys/socket.h>
#include <mutex>
#include <queue>
#include <map>
#include <string>
using namespace std;

//对dispatcher的检测集合的处理
enum class ElemType:char{ADD,DELETE,MODIFY};

struct ChannelElement
{
	ElemType type;
	Channel* channel;
};
class Dispatcher;
class EventLoop
{
public:
	EventLoop();
	EventLoop(const string threadName);
	~EventLoop();
	//启动eventLoop
	int run();
	//处理检测的被激活的fd
	int activity(int fd, int event);
	//添加type类型的任务到任务队列
	int addTask(ElemType type, Channel* channel);
	//处理任务队列的任务（添删改dispatch检测的fd）
	int handleTask();
	//处理内存释放
	int freeChannel(Channel* channel);
	//处理添加任务
	int add(Channel* channel);
	//处理删除任务
	int remove(Channel* channel);
	//处理修改任务
	int modify(Channel* channel);
#ifndef Func_Bind_True
	static int readLocalMsg(void* arg);
#else
	int readMsg();
#endif
	inline thread::id getThreadID()
	{
		return m_threadID;
	}
private:
	void taskWalkUp();
private:
	bool m_isQuit;
	//指向子类的指针 epoll,poll,select
	Dispatcher* m_dispatcher;
	//任务队列
	queue<ChannelElement*> m_taskQ;
	//channelMap
	map<int,Channel*> m_channelMap;
	//线程ID，线程名，锁
	thread::id m_threadID;
	std::string m_threadName;
	mutex m_mutex;
	int m_socketPair[2];
};
