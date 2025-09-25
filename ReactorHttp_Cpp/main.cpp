#include <unistd.h>
#include "TcpServer.h"
#include "Log.h"

int main(int argc, char* argv[])
{
#if 1
    if (argc < 3)
    {
        printf("./.out port path\n");
        return -1;
    }
    unsigned short port = atoi(argv[1]);
    chdir(argv[2]);
#else
    unsigned short port = 10000;
    chdir("/home/tinyu/httpdir/src");
#endif
    //启动服务器
    TcpServer* server = new TcpServer(port, 4);
    server->run();
    return 0;
}