#include <sys/epoll.h>
#include "../head/head.h"

void Server::errLog(const char *msg){
    cerr << __FILE__ << " " << __func__ << " " << __FILE__ << endl;
    perror(msg);
}

void Server::run(){
    printf("server run!\n");
    struct sockaddr_in cin; // 用于接收客户端的地址信息结构体
    socklen_t clen = sizeof(cin); // 客户端地址信息的长度
    int epfd = epoll_create(1);
    if(epfd == -1){
        perror("epoll error");
        return ;
    }
    struct epoll_event ev;
    ev.events = EPOLLIN;
    ev.data.fd = sfd;
    epoll_ctl(epfd,EPOLL_CTL_ADD,sfd,&ev);
    struct epoll_event evs[1024];
    int size = sizeof(evs)/sizeof(epoll_event);
    while(1){
        int num = epoll_wait(epfd,evs,size,-1);
        printf("%d",num);
        for(int i = 0;i<num;i++){
            int cfd = evs[i].data.fd;
            if(cfd == sfd){
                int newfd = accept(sfd,(struct sockaddr *)&cin,&clen);
                if(newfd==-1){
                    perror("accept error");
                    return ;
                }
                struct epoll_event ev;
                ev.events = EPOLLIN;
                ev.data.fd = newfd;
                epoll_ctl(epfd,EPOLL_CTL_ADD,newfd,&ev);

            }
            else{
                char buf[1024];
                int len = recv(cfd, buf, sizeof(buf), 0);
                if (len < 0){
                    errLog("recv error");
                    clients.erase(cfd);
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
                        broadCast(msg,cfd);
                        clients.emplace(cfd,client);
                        break;
                    }

                    case CHAT:{
                        broadCast(msg,cfd);
                        break;
                    }

                    case EXIT:{
                        sprintf(msg.text,"%s退出聊天室！",msg.name);
                        broadCast(msg,cfd);
                        clients.erase(cfd);
                        close(cfd);
                        struct epoll_event ev;
                        ev.events = EPOLLIN;
                        ev.data.fd = cfd;
                        epoll_ctl(epfd,EPOLL_CTL_DEL,cfd,&ev);
                        break;
                    }

                    default:
                        break;

                }
                    
            }
        }
    }
    close(sfd);
    close(epfd);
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


