// Exercise the exact loopback fixture socket writer under actual pressure.
#define main loopback_client_fixture_main
#include "socket_loopback.cpp"
#undef main
#include <cassert>
int main(){
 int listener=socket(AF_INET,SOCK_STREAM,0);assert(listener>=0);
 sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
 int small=1024;assert(setsockopt(listener,SOL_SOCKET,SO_RCVBUF,&small,sizeof(small))==0);
 assert(bind(listener,reinterpret_cast<sockaddr*>(&a),sizeof(a))==0&&listen(listener,1)==0);
 socklen_t len=sizeof(a);assert(getsockname(listener,reinterpret_cast<sockaddr*>(&a),&len)==0);
 Socket s;assert(connect_local(s,ntohs(a.sin_port)));
 int peer=accept(listener,nullptr,nullptr);assert(peer>=0);
 assert(setsockopt(s.fd,SOL_SOCKET,SO_SNDBUF,&small,sizeof(small))==0);
 // The receiver intentionally never drains. No allocation based on peer data.
 static std::array<uint8_t,256*1024> neutral{};
 auto start=steady_clock::now();assert(!write(&s,neutral.data(),neutral.size(),100));
 auto elapsed=duration_cast<milliseconds>(steady_clock::now()-start).count();
 assert(elapsed>=75&&elapsed<1000);
 release(&s);::close(peer);::close(listener);
 std::printf("actual TCP stalled peer refused bounded writer after %lld ms\n",(long long)elapsed);
}
