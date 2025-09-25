#include "Buffer.h"
#include <stdlib.h>
#include <string.h>
#include <sys/uio.h>
#include <sys/socket.h>
#include <unistd.h>
#include "Log.h"

Buffer::Buffer(int size) : m_capacity(size)
{
	m_data = (char*)malloc(size);
}

Buffer::~Buffer()
{
	if (m_data != nullptr)
	{
		free(m_data);
	}
}

void Buffer::reset(int size)
{
	//1.可写数据块大小 > size --- 不需要扩容
	if (writeableSize() > size)
	{
		return;
	}
	//2.可写数据块大小 + 读完的数据块大小 > size --- 不需要扩容
	else if (writeableSize() +m_readPos >= size) 
	{
		//未读数据块大小
		int data = readableSize();
		//合并数据块
		memcpy(m_data, m_data + m_readPos, (size_t)data);
		//更新位置
		m_readPos = 0;
		m_writePos = data;
	}
	//3.扩容
	else
	{
		void* temp = realloc(m_data,m_capacity + size);
		if (temp == NULL)
		{
			return;
		}
		memset((char*)temp + m_capacity, 0, (size_t)size);
		//更新数据
		m_data = static_cast<char*>(temp);
		m_capacity += size;
	}
}

int Buffer::appendString(const char* data, int size)
{
	if (data == nullptr || size <= 0)
	{
		return -1;
	}
	//看看需不需要扩容
	reset(size);
	//写入 数据拷贝
	memcpy(m_data + m_writePos, data, size);
	m_writePos += size;
	return 0;
}

int Buffer::appendString(const char* data)
{
	int size = strlen(data);
	int ret = appendString(data, size);
	return ret;
}

int Buffer::appendString(const string data)
{
	int ret = appendString(data.data());
	return ret;
}

int Buffer::socketRead(int fd)
{
	//read/recv/readv
	//得到可写数据大小
	int writeAble = writeableSize();
	struct iovec io[2];
	io[0].iov_base = m_data + m_writePos;
	io[0].iov_len = writeAble;
	char* temp = (char*)malloc(40960);
	io[1].iov_base = temp;
	io[1].iov_len = 40960;
	//返回数据大小
	int result = readv(fd, io, 2);
	if (result == -1)
	{
		return -1;
	}
	else if (result <= writeAble)
	{
		m_writePos += result;
	}
	else
	{
		m_writePos = m_capacity;
		appendString(temp, result - m_capacity);
	}
	free(temp);
	return result;
}

char* Buffer::findPos()
{
	//strstr和memmem
	char* pos = static_cast<char*>(memmem(m_data + m_readPos, readableSize(), "\r\n", 2));
	return pos;
}

int Buffer::sendData(int socket)
{
	int size = readableSize();
	if (size > 0)
	{
		//发送数据
		int byte = send(socket, m_data + m_readPos, size, MSG_NOSIGNAL);
		if (byte > 0)
		{
			//移动位置
			m_readPos += byte;
			usleep(1);
		}
		return byte;
	}
	return 0;
}
