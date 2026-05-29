  #include <cstdio>
  #include"../head/head.h"
  #include<stdio.h>
  void Client::errLog(const char *msg){
      cerr << __FILE__ << " " << __func__ << " " << __LINE__ << endl;
      perror(msg);
  }

  void Client::sendMsg(int type,const char *text){
      MSG msg;
      msg.type = type;
      strncpy(msg.name,name.c_str(),sizeof(msg.name)-1);
      strncpy(msg.text,text,sizeof(msg.text)-1);
      string data = msg.serialize();
      if(send(cfd,data.c_str(),data.size(),0) < 0){
          errLog("send error");
          exit(1);
      }
  }





  Client::Client(const char* ip,int port,string name):name(name){
      cfd = socket(AF_INET,SOCK_STREAM,0);
      if(cfd < 0){
         errLog("socket error");
          exit(1);
      }
      struct sockaddr_in cin;
      cin.sin_family = AF_INET;
      cin.sin_port = htons(port);
      inet_pton(AF_INET,ip,&cin.sin_addr.s_addr);
      if(connect(cfd,(struct sockaddr *)&cin,sizeof(cin)) < 0){
          errLog("connect error");
          exit(1);
      }
      sendMsg(LOGIN);
  }


  Client::~Client() {
      sendMsg(EXIT);
      close(cfd);
  }

  void Client::run(){
      MSG msg;
      thread my_thread(&Client::recvMsg,this);
      my_thread.detach();
      while(1){
          fgets(msg.text,sizeof(msg.text),stdin);
          msg.text[strlen(msg.text)-1] = '\0';
          if(strcmp(msg.text,"exit") == 0){
              sendMsg(EXIT);
              break;
          }
          sendMsg(CHAT,msg.text);
      }
  }


  void Client::recvMsg(){
      char buf[sizeof(MSG)];
      while(1){
          int n = recv(cfd,buf,sizeof(buf),0);
          if(n <= 0){
              errLog("recv error");
              exit(1);
          }
          MSG msg;
          msg.deserialize(string(buf,n));
          cout << msg.name << " : " << msg.text << endl;
      }
  }