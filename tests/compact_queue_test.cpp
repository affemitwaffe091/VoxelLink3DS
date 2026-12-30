#include "compact_queue.hpp"
#include <cassert>
#include <cstdio>
#include <thread>
#include <atomic>
using namespace mc;
static MeshSnapshot snap(int x){MeshSnapshot s;s.pos={x,0,0};s.states.resize(18*18*18);return s;}
static CompactMeshResult result(const MeshJob& j,std::size_t n=6){CompactMeshResult r;r.pos=j.snapshot.pos;r.generation=j.generation;r.lod_merge=j.lod_merge;r.mesh.vertices.resize(n);return r;}
int main(){
 CompactWorkQueue q;
 for(int i=0;i<4;i++)assert(q.submit(snap(i),i+1));
 assert(!q.can_submit({4,0,0})&&q.can_submit({1,0,0}));
 assert(!q.submit(snap(4),5)&&q.submit(snap(1),5));
 MeshJob j;CompactMeshResult r;
 assert(q.take(j)&&j.generation==1);
 assert(q.submit(snap(0),6));assert(!q.complete(result(j)));
 assert(q.take(j)&&j.generation==5);assert(q.complete(result(j,48000)));
 assert(q.take(j)&&j.generation==3);assert(q.complete(result(j,48000)));
 auto s=q.stats();assert(s.pending==2&&s.ready==2&&s.ready_bytes==CompactWorkQueue::max_ready_bytes);
 assert(!q.take(j));
 assert(q.poll(r)&&r.generation==5);
 q.cancel({2,0,0});assert(q.stats().ready==0);
 assert(q.take(j)&&j.generation==4);
 q.cancel({3,0,0});assert(!q.complete(result(j)));
 assert(q.take(j)&&j.generation==6);q.stop();assert(!q.reset()&&!q.complete(result(j))&&q.reset());
 assert(!q.poll(r)&&!q.take(j));
 assert(!q.submit(snap(0),100,3));
 assert(q.submit(snap(0),100,4)&&q.take(j)&&j.lod_merge==4);
 assert(q.submit(snap(0),101,1));assert(!q.complete(result(j)));
 assert(q.take(j)&&j.lod_merge==1&&j.generation==101&&q.complete(result(j)));
 assert(q.poll(r)&&r.lod_merge==1&&r.generation==101);
 // Same queue under concurrent producer/worker flow, no artificial completion
 // shortcuts: use genuine built compact mesh and validate each generation.
 World world;TextureAtlas atlas;assert(atlas.initialize());
 auto tile=diagnostic_tile(0);assert(atlas.insert(0,tile.data(),tile.size()));
 std::atomic<bool> stop{false};
 std::thread worker([&]{
   while(!stop.load()){
     MeshJob next;if(!q.take(next)){std::this_thread::yield();continue;}
     auto m=build_compact_mesh(next.snapshot,atlas);
     assert(m.stats.complete&&m.vertices.empty());
     assert(q.complete({next.snapshot.pos,next.generation,std::move(m)}));
   }
 });
 std::uint64_t issued=0,received=0;
 while(received<1000){
   if(issued<1000&&q.submit(snap(static_cast<int>(issued%7)),issued+1))++issued;
   // Do not cycle a position until earlier generation was consumed.
   while(q.poll(r)){assert(r.generation==received+1);++received;}
   if(issued-received>=6)while(received<issued-5){if(q.poll(r)){assert(r.generation==received+1);++received;}else std::this_thread::yield();}
 }
 stop=true;worker.join();q.stop();assert(q.reset());
 printf("PASS four pending / two ready; result ceiling %zu bytes; 1000 concurrent generations\n",CompactWorkQueue::max_ready_bytes);
}
