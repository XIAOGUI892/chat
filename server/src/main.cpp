#include "../head/head.h"
int main(int argc,const char* argv[]){
    if(argc != 3){
        cout << "请输入地址，端口号" <<endl;
    }
    Server server(argv[1],atoi(argv[2]));
    server.setMode(PoolMode::MODE_CACHED);
    server.run();

}