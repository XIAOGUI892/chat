#include "../head/head.h"

void Server::errLog(const char *msg){
    cerr << __FILE__ << " " << __func__ << " " << __FILE__ << endl;
    perror(msg);
}

void Server::run(){
    struct sockaddr_in cin;
    socklen_t socklen = sizeof(cin);
    fd_set readfds,tempfds;
    FD_ZERO(&readfds);
    FD_SET(sfd,&readfds);

    int maxfd = sfd;
    int newfd = -1;
    struct sockaddr_in cin_arr[1024];
    while(1){
        tempfds = readfds;
        int res = select(maxfd+1,&tempfds,NULL,NULL,NULL);
        if(res < 0){
            perror("select error");
            return ;
        }
        if(FD_ISSET(sfd,&tempfds)){
            newfd = accept(sfd,(struct sockaddr*)&cin,&socklen);
            if(newfd < 0){
                perror("accept error");
                return;
            }
            FD_SET(newfd,&readfds);
            cin_arr[newfd] = cin;
            if(maxfd < newfd){
                maxfd = newfd;
            }
        }
        for(int i = sfd+1;i<=maxfd;i++){
            if(FD_ISSET(i,&tempfds)){
                char buf[1024];
                int len = recv(i,buf,sizeof(buf),0);
                if(len < 0){
                    perror("recv error");
                    FD_CLR(i,&readfds);
                    close(i);
                    continue;
                }
                for(int k = maxfd;k>0;k--){
                    if(FD_ISSET(k,&tempfds)){
                        maxfd = k;
                        break;
                    }
                }
                
                string s(buf,len);
                MSG msg;
                msg.deserialize(s);
                int type = msg.type;
                switch(type){
                    case LOGIN:{
                        sprintf(msg.text,"欢迎%s进入聊天室！",msg.name);
                        for(int j = sfd+1;j<=maxfd;j++){
                            if(j != i && FD_ISSET(j,&readfds)){
                                send(j,msg.serialize().c_str(),msg.serialize().length(),0);
                            }
                        }
                        break;
                    }

                    case CHAT:{
                        for(int j = sfd+1;j<=maxfd;j++){
                            if(j != i && FD_ISSET(j,&readfds)){
                                send(j,msg.serialize().c_str(),msg.serialize().length(),0);
                            }
                        }
                        break;
                    }

                    case EXIT:{
                        sprintf(msg.text,"%s退出聊天室！",msg.name);
                        for(int j = sfd+1;j<=maxfd;j++){
                            if(j != i && FD_ISSET(j,&readfds)){
                                send(j,msg.serialize().c_str(),msg.serialize().length(),0);
                            }
                        }
                        FD_CLR(i,&readfds);
                        close(i);
                        break;
                    }

                    default:
                        break;
                }
            }
        }

    }
    close(sfd);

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


