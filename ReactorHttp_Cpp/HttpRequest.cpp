#include "HttpRequest.h"
#include "TcpConnection.h"
#include "HttpResponse.h"
#include <assert.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <sys/file.h>
#include <unistd.h>

#include "Log.h"

HttpRequest::HttpRequest()
{
	reset();
}

HttpRequest::~HttpRequest()
{
}

void HttpRequest::reset()
{
	m_method = m_url = m_version = string();
	m_curMode = HttpMode::RequestLine;
	m_map.clear();
}

void HttpRequest::add(const string key, const string value)
{
	if (key.empty() || value.empty())
	{
		return;
	}
	m_map.insert(make_pair(key, value));
}

string HttpRequest::find(const string key)
{
	auto it = m_map.find(key);
	if (it != m_map.end())
	{
		return m_map[key];
	}
	return string();
}

char* HttpRequest::splitHttpLine(const char* start, const char* end, const char* str, function<void(string)> callBack)
{
	//GET /xxx/xx.html HTTP/1.1
	char* spacePos = const_cast<char*>(end);
	if (str != nullptr)
	{
		spacePos = static_cast<char*>(memmem(start, end - start, str, strlen(str)));
		assert(spacePos != nullptr);
	}
	int len = spacePos - start;
	callBack(string(start,len));
	return spacePos + 1;
}

bool HttpRequest::parseHttpLine(Buffer* readbuf)
{
	//取出请求行，保存起止位置
	char* end = readbuf->findPos();
	char* start = readbuf->getData();
	int lineSize = end - start;

	//更新HttpRequest
	if (lineSize > 0)
	{
		//GET /xxx/xx.html HTTP/1.1
		//请求方式
		auto methodFunc = bind(&HttpRequest::setMethod, this, placeholders::_1);
		start = splitHttpLine(start, end, " ", methodFunc);
		//请求资源
		auto urlFunc = bind(&HttpRequest::setUrl, this, placeholders::_1);
		start = splitHttpLine(start, end, " ", urlFunc);
		//协议
		auto versionFunc = bind(&HttpRequest::setVersion, this, placeholders::_1);
		splitHttpLine(start, end, nullptr, versionFunc);

		//移动buf的readPos
		readbuf->setReadPos(lineSize + 2);

		//更新当前req模块
		setCurMode(HttpMode::RequestHead);
		return true;
	}
	return false;
}

bool HttpRequest::parseHttpHead(Buffer* readbuf)
{
	//找出\的位置('\'r\n)
	char* endPos = readbuf->findPos();
	if (endPos != nullptr)
	{
		//key
		char* start = readbuf->getData();
		int len = endPos - start;
		char* pos = static_cast<char*>(memmem(start, endPos - start, ": ", 2));
		if (pos != nullptr)
		{
			int keyLen = pos - start;
			int valueLen = endPos - pos - 2;
			if (keyLen > 0 && valueLen > 0)
			{
				string key(start, keyLen);
				string value(pos + 2, valueLen);
				//将键值对添加到数组里面
				add(key, value);
			}

			//移动位置
			readbuf->setReadPos(len+2);
		}
		else
		{
			//跳过空行
			readbuf->setReadPos(2);
			//没有键值对了(起始地址在\ 空行那里)
			/*if (strncasecmp(m_method.data(), "get", 3) == 0)
			{
				m_curMode = HttpMode::RequestFinish;
			}*/
			/*else if (strncasecmp(m_method.data(), "post", 4) == 0)
			{
				m_curMode = HttpMode::RequestBody;
			}*/
			setCurMode(HttpMode::RequestFinish);
		}
		return true;
	}
	return false;
}

bool HttpRequest::parseHttp(Buffer* readbuf, HttpResponse* response, Buffer* sendBuf, int socket)
{
	bool flag = true;
	while (m_curMode != HttpMode::RequestFinish)
	{
		switch (m_curMode)
		{
		case HttpMode::RequestLine:
			flag = parseHttpLine(readbuf);
			break;
		case HttpMode::RequestHead:
			flag = parseHttpHead(readbuf);
			break;
		case HttpMode::RequestBody:
			break;
		default:
			break;
		}
		if (!flag)
		{
			return flag;
		}
		if (m_curMode == HttpMode::RequestFinish)
		{
			// 错误处理
			//对解析的HTTP请求数据进行处理,组织响应
			handleHttp(response);
			//将要发送的响应块写入sendbuf里面，再发送
			Debug("sendData...");
			response->prepareMsg(sendBuf, socket);

		}
	}
	m_curMode = HttpMode::RequestLine;
	return flag;
}

bool HttpRequest::handleHttp(HttpResponse* response)
{
	if (strcasecmp(m_method.data(), "GET") != 0)
	{
		return -1;
	}
	m_url = decodeMsg(m_url);
	// 处理客户端请求的静态资源(目录或者文件)
	const char* file = nullptr;
	if (strcmp(m_url.data(), "/") == 0)
	{
		file = "./";
	}
	else
	{
		file = m_url.data() + 1;
	}
	// 获取文件属性
	struct stat st;
	int ret = stat(file, &st);
	//将response里面的数据补充完整
	if (ret == -1)
	{
		Debug("-----------1");
		// 文件不存在 -- 回复404
		//状态行
		response->setCode(StatusCode::NotFound);
		response->setFileName("404.html");
		//响应头
		response ->add("Content-Type", getFileType(".html"));
		response->m_sendResponse = sendFile;
		return 0;
	}
	//状态行
	response->setCode(StatusCode::OK);
	response->setFileName(file);
	// 判断文件类型
	if (S_ISDIR(st.st_mode))
	{
		// 把这个目录中的内容发送给客户端
		// 响应头
		response->add("Content-Type", getFileType(".html"));
		response->m_sendResponse = sendDir;
	}
	else
	{
		// 把文件的内容发送给客户端
		// 响应头
		response->add("Content-Type", getFileType(file));
		response->add("Content-Length", to_string(st.st_size));
		response->m_sendResponse = sendFile;
	}
	return false;
}

// 将字符转换为整形数
int HttpRequest::hexToDec(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;

	return 0;
}

string HttpRequest::decodeMsg(string msg)
{
	string str = string();
	const char* from = msg.data();
	for (; *from != '\0'; ++from)
	{
		// isxdigit -> 判断字符是不是16进制格式, 取值在 0-f
		// Linux%E5%86%85%E6%A0%B8.jpg
		if (from[0] == '%' && isxdigit(from[1]) && isxdigit(from[2]))
		{
			// 将16进制的数 -> 十进制 将这个数值赋值给了字符 int -> char
			// B2 == 178
			// 将3个字符, 变成了一个字符, 这个字符就是原始数据
			str.append(1, hexToDec(from[1]) * 16 + hexToDec(from[2]));

			// 跳过 from[1] 和 from[2] 因此在当前循环中已经处理过了
			from += 2;
		}
		else
		{
			// 字符拷贝, 赋值
			str.append(1, *from);
		}
	}
	str.append(1, '\0');
	return str;
}

const string HttpRequest::getFileType(const string name)
{
	// a.jpg a.mp4 a.html
// 自右向左查找‘.’字符, 如不存在返回NULL
	const char* dot = strrchr(name.data(), '.');
	if (dot == nullptr)
		return "text/plain; charset=utf-8";	// 纯文本
	if (strcmp(dot, ".html") == 0 || strcmp(dot, ".htm") == 0)
		return "text/html; charset=utf-8";
	if (strcmp(dot, ".jpg") == 0 || strcmp(dot, ".jpeg") == 0)
		return "image/jpeg";
	if (strcmp(dot, ".gif") == 0)
		return "image/gif";
	if (strcmp(dot, ".png") == 0)
		return "image/png";
	if (strcmp(dot, ".css") == 0)
		return "text/css";
	if (strcmp(dot, ".au") == 0)
		return "audio/basic";
	if (strcmp(dot, ".wav") == 0)
		return "audio/wav";
	if (strcmp(dot, ".avi") == 0)
		return "video/x-msvideo";
	if (strcmp(dot, ".mov") == 0 || strcmp(dot, ".qt") == 0)
		return "video/quicktime";
	if (strcmp(dot, ".mpeg") == 0 || strcmp(dot, ".mpe") == 0)
		return "video/mpeg";
	if (strcmp(dot, ".vrml") == 0 || strcmp(dot, ".wrl") == 0)
		return "model/vrml";
	if (strcmp(dot, ".midi") == 0 || strcmp(dot, ".mid") == 0)
		return "audio/midi";
	if (strcmp(dot, ".mp3") == 0)
		return "audio/mpeg";
	if (strcmp(dot, ".ogg") == 0)
		return "application/ogg";
	if (strcmp(dot, ".pac") == 0)
		return "application/x-ns-proxy-autoconfig";

	return "text/plain; charset=utf-8";
}

void HttpRequest::sendDir(string dirName, Buffer* sendBuf, int cfd)
{
	char buf[4096] = { 0 };
	sprintf(buf, "<html><head><title>%s</title></head><body><table>", dirName.data());
	struct dirent** namelist;
	int num = scandir(dirName.data(), &namelist, NULL, alphasort);
	for (int i = 0; i < num; ++i)
	{
		// 取出文件名 namelist 指向的是一个指针数组 struct dirent* tmp[]
		char* name = namelist[i]->d_name;
		struct stat st;
		char subPath[1024] = { 0 };
		sprintf(subPath, "%s/%s", dirName.data(), name);
		stat(subPath, &st);
		if (S_ISDIR(st.st_mode))
		{
			// a标签 <a href="">name</a>
			sprintf(buf + strlen(buf),
				"<tr><td><a href=\"%s/\">%s</a></td><td>%ld</td></tr>",
				name, name, st.st_size);
		}
		else
		{
			sprintf(buf + strlen(buf),
				"<tr><td><a href=\"%s\">%s</a></td><td>%ld</td></tr>",
				name, name, st.st_size);
		}
		//send(cfd, buf, strlen(buf), 0);
		//不用send，而是写入sendBuf里面
		sendBuf->appendString(buf);
#ifndef MSG_SEND_AUTO
		sendBuf->sendData(cfd);
#endif

		memset(buf, 0, sizeof(buf));
		free(namelist[i]);
	}
	sprintf(buf, "</table></body></html>");
	//send(cfd, buf, strlen(buf), 0);
	sendBuf->appendString(buf);
#ifndef MSG_SEND_AUTO
	sendBuf->sendData(cfd);
#endif

	free(namelist);
	return;

}

void HttpRequest::sendFile(string fileName, Buffer* sendBuf, int cfd)
{
	// 1. 打开文件
	int fd = open(fileName.data(), O_RDONLY);
	assert(fd > 0);
	while (1)
	{
		char buf[1024];
		int len = read(fd, buf, sizeof buf);
		if (len > 0)
		{
			//send(cfd, buf, len, 0);
			//usleep(10); 
			sendBuf->appendString(buf, len);
#ifndef MSG_SEND_AUTO
			sendBuf->sendData(cfd);
#endif
		}
		else if (len == 0)
		{
			break;
		}
		else
		{
			close(fd);
			perror("read");
		}
	}
	close(fd);
	return;

}