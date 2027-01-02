#include "tcp_client.hpp"
#include "common_view.hpp"
#ifndef __3DS__
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <poll.h>
#include <fcntl.h>
#include <cerrno>
#include <chrono>
#include <openssl/rand.h>
#include <cstdio>
#include <cstdlib>
#include <string>
namespace {
using namespace std::chrono;
struct Socket {int fd=-1;};
void release(void* p){auto&s=*static_cast<Socket*>(p);if(s.fd>=0){::close(s.fd);s.fd=-1;}}
bool transfer(void* c,uint8_t* p,size_t n,unsigned ms,bool send){
 auto& s=*static_cast<Socket*>(c);auto end=steady_clock::now()+milliseconds(ms);size_t pos=0;
 while(pos<n){auto remain=duration_cast<milliseconds>(end-steady_clock::now()).count();if(remain<=0)return false;
  pollfd wait{s.fd,short(send?POLLOUT:POLLIN),0};int r=poll(&wait,1,int(remain));if(r<0&&errno==EINTR)continue;if(r<=0||!(wait.revents&wait.events))return false;
  auto k=send?::send(s.fd,p+pos,n-pos,MSG_NOSIGNAL) : ::recv(s.fd,p+pos,n-pos,0);
  if(k<0&&(errno==EAGAIN||errno==EWOULDBLOCK||errno==EINTR))continue;
  if(k<=0)return false;
  pos+=size_t(k);
 }return true;
}
bool read(void*c,uint8_t*p,size_t n,unsigned ms){return transfer(c,p,n,ms,false);}
bool write(void*c,const uint8_t*p,size_t n,unsigned ms){return transfer(c,const_cast<uint8_t*>(p),n,ms,true);}
bool random(uint8_t*p,size_t n){return n<=32&&RAND_bytes(p,int(n))==1;}
bool connect_local(Socket& s,unsigned port){
 s.fd=socket(AF_INET,SOCK_STREAM,0);if(s.fd<0)return false;
 sockaddr_in address{};address.sin_family=AF_INET;address.sin_port=htons(uint16_t(port));address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
 if(fcntl(s.fd,F_SETFL,O_NONBLOCK)<0){release(&s);return false;}
 int r=connect(s.fd,reinterpret_cast<sockaddr*>(&address),sizeof(address));if(r<0&&errno!=EINPROGRESS){release(&s);return false;}
 pollfd wait{s.fd,POLLOUT,0};int err=0;socklen_t len=sizeof(err);
 if(poll(&wait,1,1000)!=1||getsockopt(s.fd,SOL_SOCKET,SO_ERROR,&err,&len)||err){release(&s);return false;}
 sockaddr_in peer{};len=sizeof(peer);if(getpeername(s.fd,reinterpret_cast<sockaddr*>(&peer),&len)||peer.sin_family!=AF_INET||peer.sin_addr.s_addr!=htonl(INADDR_LOOPBACK)||peer.sin_port!=address.sin_port){release(&s);return false;}return true;
}
}
int main(int argc,char**argv){
 // Only test harness may supply a numeric ephemeral loopback port and one-time
 // neutral pairing key through its private pipe, never command-line secrets.
 if(argc!=2)return 1;
 char* end=nullptr;unsigned long port=std::strtoul(argv[1],&end,10);if(!end||*end||port<1024||port>65535)return 1;
 companion::Digest key{};if(std::fread(key.data(),1,key.size(),stdin)!=key.size())return 1;
 Socket sock;companion::TcpFixtureClient c;bool ok=connect_local(sock,unsigned(port))&&c.pair({&sock,read,write,release},companion::platform_crypto(random),key);
 volatile uint8_t* p=key.data();for(size_t i=0;i<key.size();++i)p[i]=0;
 if(!ok){release(&sock);return 2;}
 companion::CommonMaps maps;maps.block[0]=0;maps.item[0]=0;for(unsigned i=1;i<31;++i)maps.block[i]=100+i;maps.item[1]=65;maps.item[2]=66;maps.entity[2]=17;
 companion::CommonView view;if(!view.begin(1,maps))return 2;
 for(unsigned i=0;i<512;++i){uint8_t k;if(!c.receive(k)){view.close();std::printf("closed generation=%u entities=%zu inventory=%u paired=%d\n",c.state().generation,c.state().entities.size(),c.state().inventory[0].count,c.paired());return 3;}
  if(!view.update(1,c))return 6;
  const auto&s=c.state();
  if(k==2)std::printf("section=%zu value=%u common=%u\n",s.sections.size(),s.sections.begin()->second[4095],view.world().block(15,15,15));
  if(k==4){auto e=s.entities.begin()->second;std::printf("entity=%zu xyz=%d,%d,%d kind=%u\n",s.entities.size(),e.x,e.y,e.z,e.kind);auto& actual=view.gameplay().entities()[0];std::printf("common_entity type=%u x=%.3f\n",actual.type,actual.position.x);}
  if(k==5)std::printf("inventory=%u common_item=%u count=%d known=%d\n",s.inventory[0].count,view.gameplay().player_inventory()[0].item,view.gameplay().player_inventory()[0].count,view.gameplay().player_inventory_slot_known(0));
  if(k==10){std::printf("resource=%zu\n",s.resource.size());if(!c.input(1,1))return 4;}
  if(k==9)std::printf("tick=%u\n",s.tick);
  if(k==8){std::printf("native closed entities=%zu inventory=%u sections=%zu paired=%d\n",s.entities.size(),s.inventory[0].count,s.sections.size(),c.paired());std::printf("common closed world=%zu actors=%zu active=%d\n",view.world().section_count(),view.gameplay().entities().size(),view.session()!=0);return 0;}
 }
 return 5;
}
#endif
