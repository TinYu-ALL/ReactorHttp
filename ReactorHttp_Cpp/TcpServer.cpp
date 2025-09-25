#include "TcpServer.h"
#include <arpa/inet.h>
#include "TcpConnection.h"
#include "Log.h"

TcpServer::TcpServer(unsigned short port, int threadNum)
{
	m_port = port;
	m_mainLoop = new EventLoop();
	m_threadNum = threadNum;
	m_threadPool = new ThreadPool(m_mainLoop, threadNum);
	setListen();
}

TcpServer::~TcpServer()
{
	delete m_mainLoop;
	delete m_threadPool;
}

void TcpServer::setListen()
{
	//1.创建套接字
	m_lfd = socket(AF_INET, SOCK_STREAM, 0);
	if (m_lfd == -1)
	{
		perror("socket");
		return;
	}
	//2.设置端口复用
	int opt = 1;
	int ret = setsockopt(m_lfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
	if (ret == -1)
	{
		perror("setsocketopt");
		return;
	}
	//3.绑定port和IP
	struct sockaddr_in addr;
	addr.sin_addr.s_addr = INADDR_ANY;
	addr.sin_family = AF_INET;
	addr.sin_port = htons(m_port);
	ret = bind(m_lfd, (struct sockaddr*)&addr, sizeof addr);
	if (ret == -1)
	{
		perror("bind");
		return ;
	}
	//4.开启监听
	ret = listen(m_lfd, 128);
	if (ret == -1)
	{
		perror("listen");
		return;
	}
}

void TcpServer::run()
{
	//1.启动线程池
	m_threadPool->run();
	//2.添加监听任务到主反应堆的任务链表里面,让反应堆进行处理
	//创建channel实例
	Channel* channel = new Channel(m_lfd,
		FDevents::ReadEvent, acceptConnection, nullptr, nullptr, this);
	m_mainLoop->addTask(ElemType::ADD, channel);
	//3.启动主反应堆
	Debug("startServer...");
	m_mainLoop->run();
}

int TcpServer::acceptConnection(void* arg)
{
	Debug("newConnection...");
	//1.和客户端建立连接
	TcpServer* server = static_cast<TcpServer*>(arg);
	int cfd = accept(server->m_lfd, NULL, NULL);
	// 2.和客户端进行数据通信（让子线程处理）
	//取出线程池中的某个线程的反应堆模型
	EventLoop* evLoop = server->m_threadPool->takeEvLoop();
	new TcpConnection(evLoop, cfd);
	return 0;
}