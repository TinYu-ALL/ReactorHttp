#pragma once
#include <string>
using namespace std;
/*
data									data									data
|										|读了									|
================================	-->	=================================	-->	=======================
|											|		写了	|	没写			| 写了 |读了  没写
readPos										readPos			writePos		readPos	 writePos
writePos
*/


class Buffer
{
public:
	Buffer(int size);
	~Buffer();
	//需不需要扩容数据块 参数为要写的数据的容量
	void reset(int size);

	//返回可读数据块大小
	inline int readableSize()
	{
		return m_writePos - m_readPos;
	}
	//返回可写数据块大小
	inline int writeableSize()
	{
		return m_capacity - m_writePos;
	}

	//直接写数据 有大小参数
	int appendString(const char* data, int size);
	//直接写数据 没有大小参数
	int appendString(const char* data);
	int appendString(const string data);
	//通过套接字写入
	int socketRead(int fd);

	//通过\r\n，返回第一个\的位置
	char* findPos();
	//读数据并通过套接字发送数据
	int sendData(int socket);
	//得到可读区域的起始地址
	inline char* getData()
	{
		return m_data + m_readPos;
	}
	//向后移动count个位置
	inline void setReadPos(int count)
	{
		m_readPos += count;
	}
private:
	char* m_data;
	int m_capacity;
	int m_readPos = 0;
	int m_writePos = 0;
};
