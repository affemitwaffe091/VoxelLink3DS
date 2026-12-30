// Host-only status query, never enters login or play.
#ifdef __3DS__
#error Host qualification tool only.
#endif
#include "mc_protocol.hpp"
#include <chrono>
#include <thread>
#include <charconv>
#include <cstdio>
#include <cstring>
int main(int argc,char** argv){
    if(argc!=2)return 2;
    unsigned port=0;const char* last=argv[1]+std::strlen(argv[1]);
    auto parsed=std::from_chars(argv[1],last,port);
    if(parsed.ec!=std::errc{}||parsed.ptr!=last||!port||port>65535)return 2;
    mc::Protocol protocol;mc::SocketSession socket;
    // Deliberately use general status connection, not fixture login transport.
    if(!protocol.begin_status("127.0.0.1",uint16_t(port))||
       !socket.connect("127.0.0.1",uint16_t(port),2000))return 3;
    auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    while(protocol.state()!=mc::State::status_done&&std::chrono::steady_clock::now()<deadline){
        if(!socket.pump(protocol))return 4;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    if(protocol.state()!=mc::State::status_done)return 5;
    socket.close();
    // Do not print arbitrary server-supplied status strings/control sequences.
    if(protocol.status_response().size()>65536)return 6;
    std::printf("status_hex=");
    for(unsigned char c:protocol.status_response())std::printf("%02x",unsigned(c));
    std::printf("\n");
    return 0;
}
