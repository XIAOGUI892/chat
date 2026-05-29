
#include"../head/head.h"
int main(int argc,const char *argv[]){
    if(argc!=4){
        perror("请输入地址，端口号，用户名");
        return -1;
    }
    Client client(argv[1],atoi(argv[2]),argv[3]);
    client.run();
}