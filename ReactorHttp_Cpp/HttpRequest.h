#pragma once
#include "Buffer.h"
#include "HttpResponse.h"
#include <map>
#include <string>
using namespace std;

//模块枚举
enum class HttpMode : char
{
	RequestLine,
	RequestHead,
	RequestBody,
	RequestFinish
};

class HttpRequest
{
public:
	HttpRequest();
	~HttpRequest();
	//重置HTTP请求
	void reset();
	//得到当前模块的类型
	inline HttpMode modeGet()
	{
		return m_curMode;
	}
	//添加键值对到结构体数组中
	void add(const string key, const string value);
	//查找key值对应的value
	string find(const string key);
	//解析请求行
	bool parseHttpLine(Buffer* readbuf);
	//解析请求头(一行)
	bool parseHttpHead(Buffer* readbuf);
	//解析HTTP(解析，组织响应块，发送)
	bool parseHttp(Buffer* readbuf,HttpResponse* response,Buffer* sendBuf, int socket);

	//处理HTTP(GET),组织响应块
	bool handleHttp(HttpResponse* response);
	//解码
	string decodeMsg(string from);
	const string getFileType(const string name);
	static void sendDir(string dirName, Buffer* sendBuf, int cfd);
	static void sendFile(string fileName, Buffer* sendBuf, int cfd);
	inline void setMethod(string method)
	{
		m_method = method;
	}
	inline void setUrl(string url)
	{
		m_url = url;
	}
	inline void setVersion(string version)
	{
		m_version = version;
	}
	inline void setCurMode(HttpMode mode)
	{
		m_curMode = mode;
	}
private:
	char* splitHttpLine(const char* start, const char* end, const char* str,
		function<void(string)> callBack);
	int hexToDec(char c);
private:
	string m_method;
	string m_url;
	string m_version;
	map<string, string> m_map;
	//现在是什么模块
	HttpMode m_curMode;
};

