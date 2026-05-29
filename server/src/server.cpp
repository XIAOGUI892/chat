#include "../head/head.h"

void Server::errLog(const char *msg){
    cerr << __FILE__ << " " << __func__ << " " << __FILE__ << endl;
    perror(msg);
}

void Server::run(){
    while(1){
        struct sockaddr_in cin; // 用于接收客户端的地址信息结构体
        socklen_t clen = sizeof(cin); // 客户端地址信息的长度
        // 阻塞接收客户端连接请求
        int client_fd = accept(sfd, (struct sockaddr *)&cin, &clen);
        if (client_fd < 0)
        {
            errLog("accept error");
            continue; // 继续接收下一个
        }
        pool.submitTask(make_shared<MyTask>(client_fd,cin,bind(&Server::handlerClient,this,placeholders::_1,placeholders::_2)));
    
    }
}

void Server::handlerClient(int cfd,struct sockaddr_in cin){
    char buf[1024];
    while(1){
        int len = recv(cfd, buf, sizeof(buf), 0);
        if (len < 0){
            errLog("recv error");
            auto it = clients.begin();
            while (it != clients.end())
            {
                if (it->second.fd == cfd) // 在容器中找到当前套接字
                {
                    clients.erase(it); // 将当前套接字从列表中移除
                    break;
                }
                ++it; // 指针向后偏移
            }
            break;
        }
        string s(buf, len);
        MSG msg;
        msg.deserialize(s);
        int type = msg.type;
        switch(type){
            case LOGIN:{
                Client client;
                client.fd = cfd;
                client.cin = cin;
                
                sprintf(msg.text,"欢迎%s进入聊天室！",msg.name);
                {
                    unique_lock<mutex>lock(mtx);
                    broadCast(msg,cfd);
                    clients.emplace(cfd,client);
                }
                break;
            }

            case CHAT:{
                unique_lock<mutex>lock(mtx);
                broadCast(msg,cfd);
                break;
            }

            case EXIT:{
                sprintf(msg.text,"欢迎%s退出聊天室！",msg.name);
                {
                    unique_lock<mutex>lock(mtx);
                    broadCast(msg,cfd);
                    for(auto it = clients.begin();it != clients.end();it++){
                        if(it->second.fd == cfd){
                            clients.erase(it);
                            close(cfd);
                            break;
                        }
                    }
                }
                break;
            }
        }

        
    }

}

Server::Server(const char* ip,int port){
     sfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sfd < 0)
    {
        perror("socket error");
        return;
    }
    // 端口号快速重用
    int reuse = 1;
    if (setsockopt(sfd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0)
    {
        perror("setsockopt error");
        return;
    }
    // 填充地址信息结构体
    struct sockaddr_in sin;
    sin.sin_family = AF_INET; // 通信域 IpV4
    sin.sin_port = htons(port); // 端口号
    sin.sin_addr.s_addr = inet_addr(ip); // ip地址
    // 绑定地址信息结构体
    if (bind(sfd, (struct sockaddr *)&sin, sizeof(sin)) < 0)
    {
        perror("bind error");
        return;
    }
    // 启动监听
    if (listen(sfd, 10) < 0)
    {
        perror("listen error");
        return;
    }
}


void Server::broadCast(MSG msg,int exclude){
    string data = msg.serialize();
    for(auto it:clients){
        if(it.second.fd != exclude){
            send(it.second.fd,data.c_str(),data.length(),0);
        }
    }
}

Server::~Server() = default;


