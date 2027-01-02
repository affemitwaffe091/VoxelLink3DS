#include "mc_protocol.hpp"
#include "connection_dial.hpp"
#include <thread>
#include <chrono>
#include <cassert>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <iostream>
int main(){
    int fd=socket(AF_INET,SOCK_STREAM,0); assert(fd>=0);
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    assert(bind(fd,reinterpret_cast<sockaddr*>(&a),sizeof(a))==0);
    socklen_t len=sizeof(a);assert(getsockname(fd,reinterpret_cast<sockaddr*>(&a),&len)==0);
    mc::SocketSession s;
    assert(!s.connect("127.0.0.1",ntohs(a.sin_port),500));
    assert(!s.error().empty());
    std::cout<<s.error()<<"\n";
    assert(listen(fd,1)==0);
    assert(s.connect("127.0.0.1",ntohs(a.sin_port),500));
    int peer=accept(fd,nullptr,nullptr);assert(peer>=0);
    close(peer);s.close();
    {
        mc::Endpoint endpoint{"127.0.0.1",ntohs(a.sin_port),true};mc::ConnectionDialJob job(endpoint,5,500,50);
        job.run();assert(job.done()&&job.ready());peer=accept(fd,nullptr,nullptr);assert(peer>=0);
        std::this_thread::sleep_for(std::chrono::milliseconds(70));
        assert(!job.ready()&&job.error().find("expired")!=std::string::npos);close(peer);
    }
    close(fd);
    assert(!s.connect("127.0.0.1",0,500));
    std::cout<<"bounded TCP, refusal and reconnect passed\n";
}
