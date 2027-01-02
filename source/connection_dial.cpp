#include "connection_dial.hpp"
#include "dns_srv.hpp"
#include <utility>
namespace mc {
ConnectionDialJob::ConnectionDialJob(Endpoint endpoint,uint64_t generation,int timeout_ms,int adoption_timeout_ms):
    endpoint_(std::move(endpoint)),generation_(generation),timeout_ms_(timeout_ms),adoption_timeout_ms_(adoption_timeout_ms){}
bool ConnectionDialJob::matches(const Endpoint& endpoint,uint64_t generation)const{
    return generation&&generation==generation_&&endpoint.host==endpoint_.host&&endpoint.port==endpoint_.port&&endpoint.explicit_port==endpoint_.explicit_port;
}
std::string ConnectionDialJob::error()const{
    if(!done())return {};
    if(cancelled_.load(std::memory_order_acquire))return "Connection cancelled";
    if(consumed_)return "Connection already consumed";
    if(success_&&std::chrono::steady_clock::now()>=adoption_deadline_)return "Connected socket expired before handshake; retry connection";
    return error_;
}
void ConnectionDialJob::run(){
    if(started_.exchange(true,std::memory_order_acq_rel))return;
    auto finish=[&](const std::string& reason){error_=reason;done_.store(true,std::memory_order_release);};
    if(cancelled_.load(std::memory_order_acquire)){finish("Connection cancelled");return;}
    Endpoint parsed;
    if(!generation_||timeout_ms_<=0||timeout_ms_>10000||adoption_timeout_ms_<50||adoption_timeout_ms_>10000||!parse_endpoint(endpoint_text(endpoint_),parsed)||
       parsed.host!=endpoint_.host||parsed.port!=endpoint_.port||parsed.explicit_port!=endpoint_.explicit_port){
        finish("Invalid connection endpoint");return;
    }
    transport_=endpoint_;
    if(!endpoint_.explicit_port&&resolve_minecraft_srv(endpoint_,transport_)==SrvResult::refused){finish("DNS SRV declares service unavailable");return;}
    if(cancelled_.load(std::memory_order_acquire)){finish("Connection cancelled");return;}
    if(!socket_.connect(transport_.host,transport_.port,timeout_ms_,&cancelled_)){finish(socket_.error());return;}
    if(cancelled_.load(std::memory_order_acquire)){socket_.close();finish("Connection cancelled");return;}
    adoption_deadline_=std::chrono::steady_clock::now()+std::chrono::milliseconds(adoption_timeout_ms_);success_=true;finish({});
}
bool ConnectionDialJob::adopt(SocketSession& destination,const Endpoint& expected,uint64_t generation){
    if(!matches(expected,generation)||!ready())return false;
    if(!destination.adopt_connected(socket_,transport_.host,transport_.port))return false;
    consumed_=true;success_=false;return true;
}
}
