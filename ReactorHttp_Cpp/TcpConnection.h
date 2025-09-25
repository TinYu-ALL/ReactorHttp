#pragma once
#include "EventLoop.h"
#include "Buffer.h"
#include "HttpRequest.h"

//有两种发送数据的方式,定义了就是第一种
//1.写完再发	2.***写一部分发一部分***
//#define MSG_SEND_AUTO

class TcpConnection
{
public:
	TcpConnection(EventLoop* evLoop, int fd);
	~TcpConnection();
	static int handleWrite(void* arg);
	static int handleRead(void* arg);
	static int destroy(void* arg);
private:
	EventLoop* m_evLoop;
	Buffer* m_readBuff;
	Buffer* m_sendBuff;
	Channel* m_channel;
	string m_name;
	//http
	HttpRequest* m_request;
	HttpResponse* m_response;
};
