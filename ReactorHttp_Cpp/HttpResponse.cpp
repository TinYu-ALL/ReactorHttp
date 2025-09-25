#include "HttpResponse.h"
#include "TcpConnection.h"
#include "HttpRequest.h"

#include "Log.h"

HttpResponse::HttpResponse()
{
	m_code = StatusCode::UnKonw;
	m_fileName = string();
	m_map.clear();
	m_sendResponse = nullptr;
}

HttpResponse::~HttpResponse()
{
}

void HttpResponse::add(const string key, const string value)
{
	if (key.empty() || value.empty())
	{
		return;
	}
	m_map.insert(make_pair(key, value));
}

void HttpResponse::prepareMsg(Buffer* sendBuf, int socket)
{
	//状态行
	char temp[1024] = { 0 };
	int code = static_cast<int>(m_code);
	sprintf(temp, "HTTP/1.1 %d %s\r\n", code, m_codeMsg.at(code).data());
	//string temp = "HTTP/1.1 " + static_cast<string>(m_code)  + " " + m_Description + ''\r\n";
	sendBuf->appendString(temp);
	//响应头
	for (auto it = m_map.begin(); it != m_map.end(); ++it)
	{
		sprintf(temp, "%s: %s\r\n", it->first.data(), it->second.data());
		sendBuf->appendString(temp);
	}
	//空行
	sendBuf -> appendString("\r\n");
#ifndef MSG_SEND_AUTO
	sendBuf ->sendData(socket);
#endif
	//响应体
	m_sendResponse(m_fileName, sendBuf, socket);
}