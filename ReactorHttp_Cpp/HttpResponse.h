#pragma once
#include "Buffer.h"
#include <map>
#include <functional>
using namespace std;

//状态码
enum class StatusCode
{
	UnKonw,
	OK = 200,
	MovedPermanently = 301,
	MovedTemporarily = 302,
	BadRequest = 400,
	NotFound = 404,
};

class HttpResponse
{
public:
	//回调函数 响应体
	function<void(const string, Buffer*, int)> m_sendResponse;
	HttpResponse();
	~HttpResponse();
	//添加响应头键值对
	void add(const string key, const string value);
	//组织HTTP数据块
	void prepareMsg(Buffer* sendBuf, int socket);
	inline void setCode(StatusCode code)
	{
		m_code = code;
	}
	inline void setFileName(string name)
	{
		m_fileName = name;
	}
private:
	//状态行：（协议） 状态码 描述信息
	StatusCode m_code;
	const map<int, string> m_codeMsg =
	{
		{200,"ok"},
		{301,"MovedPermanently"},
		{302,"MovedTemporarily"},
		{400,"BadRequest"},
		{404,"NotFound"}
	};
	//响应头 --键值对
	map<string, string> m_map;
	//发送的目录或文件的名字
	string m_fileName;
};

