#pragma once
#include <functional>
using namespace std;

//要用函数包装器和bind，不用函数指针
#define Func_Bind_True

#ifndef Func_Bind_True
using handleFunc = int(*)(void*);
#endif

//自定义的文件描述符的事件
enum class FDevents
{
	TimeOut = 0x01,
	WriteEvent = 0x02,
	ReadEvent = 0x04
};

class Channel
{
public:
#ifdef Func_Bind_True
	using handleFunc = function<int(void*)>;
#endif
	Channel(int fd, FDevents events, handleFunc readFunc, handleFunc writeFunc, handleFunc destroyFunc, void* arg);
	//回调函数
	handleFunc readCallback;
	handleFunc writeCallback;
	handleFunc destroyCallback;
	//修改fd的写事件（检测/不检测）
	void writeEventEnable(bool flag);
	//判断是否需要检测文件描述符的写事件
	bool isWriteEventEnable();
	//内联展开函数，减少调用开销
	inline int getSocket()
	{
		return m_fd;
	}
	inline int getEvents()
	{
		return m_events;
	}
	inline const void* getArg()
	{
		return m_arg;
	}
private:
	//文件描述符
	int m_fd;
	//检测的事件（读.写） 
	int m_events;
	//回调函数的参数
	void* m_arg;
};
