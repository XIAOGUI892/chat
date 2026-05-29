const int LOGIN = 0;
const int CHAT = 1;
const int EXIT = 2;
#include<myhead.h>
#include<string>
#include<iostream>
#include<thread>
using namespace std;
class Client{
public:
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
    void errLog(const char *msg);
    Client(const char* ip,int port,string name);
    ~Client();
    void sendMsg(int type,const char *text = "");
    void recvMsg();
private:
    int cfd;
    string name;



};