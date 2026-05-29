#include <myhead.h>
#include "/home/tcz/threadpool/threadpool.h"
#include <mutex>
#include<vector>
#include<thread>
#include<unordered_map>
#include <iostream>

const int LOGIN = 0;
const int CHAT = 1;
const int EXIT = 2;

using namespace std;
class Server{
public:
    struct Client{
        int fd;
        struct sockaddr_in cin;
    };

    struct MSG{
        int type;
        char name[100];
        char text[200];
        string serialize() const{
            string data;
            data.append(reinterpret_cast<const char *>(&type), sizeof(type));
            data.append(name,sizeof(name));
            data.append(text,sizeof(text));
            return data;
        }

        void deserialize(string data){
            int offset = 0;
            memcpy(&type, data.c_str() + offset, sizeof(type));
            offset+= sizeof(type);
            memcpy(name,data.c_str()+offset,sizeof(name));
            offset+= sizeof(name);
            memcpy(text,data.c_str()+offset,sizeof(text));
            
        }


        
        
    };


    void run();
    Server(const char* ip,int port);
    ~Server();
    void errLog(const char *msg);
    void broadCast(MSG msg,int exclude);
private:
    mutex mtx;
    unordered_map<int, Client>clients;
    int sfd;
};