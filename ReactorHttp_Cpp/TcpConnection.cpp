#include "TcpConnection.h"
#include <stdio.h>
#include <stdlib.h>
#include "Log.h"

TcpConnection::TcpConnection(EventLoop* evLoop, int fd)
{
	m_evLoop = evLoop;
	m_name = "TcpConnection-" + to_string(fd);
	m_readBuff = new Buffer(10240);
	m_sendBuff = new Buffer(10240);
	m_response = new HttpResponse();
	m_request = new HttpRequest();
	m_channel = new Channel(fd, FDevents::ReadEvent, handleRead, handleWrite, destroy, this);
	m_evLoop->addTask(ElemType::ADD, m_channel);
}

TcpConnection::~TcpConnection()
{
	if (m_readBuff && m_readBuff->readableSize() == 0 && 
		m_sendBuff && m_sendBuff->readableSize() == 0)
	{
		delete m_readBuff;
		delete m_sendBuff;
		m_evLoop->freeChannel(m_channel);
		delete m_request;
		delete m_response;
	}
	Debug("close: %s", m_name.c_str());
}


int TcpConnection::handleRead(void* arg)
{
	struct TcpConnection* conn = static_cast<TcpConnection*>(arg);
	//接收数据
	int result = conn->m_readBuff->socketRead(conn->m_channel->getSocket());
	Debug("recvData: %s", conn->m_readBuff->getData());
	if (result > 0)
	{
		//接收到了HTTP请求，解析
#ifdef MSG_SEND_AUTO
		//添加写事件的检测,放入evloop
		conn->m_channel->writeEventEnable( true);
		conn->m_evLoop->addTask(ElemType::MODIFY, conn->m_channel);
#endif
		bool flag = conn->m_request ->parseHttp(conn->m_readBuff, conn->m_response, 
			conn->m_sendBuff, conn->m_channel->getSocket());
		if (!flag)
		{
			//解析出问题了
			string errorMsg = "HTTP/1.1 400 Bad Request\r\n\r\n";
			conn->m_sendBuff->appendString(errorMsg);
		}
	}
	else
	{
#ifdef MSG_SEND_AUTO
		//断开连接 
		conn->m_evLoop->addTask(ElemType::DELETE, conn->m_channel);
#endif
	}
#ifndef MSG_SEND_AUTO
	//因为是写一部分发一部分，到这已经发完了
	//断开连接 
	conn->m_evLoop->addTask(ElemType::DELETE, conn->m_channel);
#endif
	return 0;
}

int TcpConnection::handleWrite(void* arg)
{
	Debug("sendData...(handleWrite)");
	struct TcpConnection* conn = static_cast<TcpConnection*>(arg);
	int byte = conn->m_sendBuff->sendData(conn->m_channel->getSocket());
	//发送了数据
	if (byte > 0)
	{
		//发完了没有
		if (conn->m_sendBuff->readableSize() == 0)
		{
			//发完了
			//1.去掉写事件的检测
			conn->m_channel->writeEventEnable(false);
			//2.从evloop模型里面添加修改任务
			conn->m_evLoop->addTask(ElemType::MODIFY, conn->m_channel);
			//3.删除节点的检测	销毁connection
			conn->m_evLoop->addTask(ElemType::DELETE, conn->m_channel);
		}
	}
	return 0;
}

int TcpConnection::destroy(void* arg)
{
	TcpConnection* conn = static_cast<TcpConnection*>(arg);
	if (conn != nullptr)
	{
		delete conn;
	}
	return 0;
}