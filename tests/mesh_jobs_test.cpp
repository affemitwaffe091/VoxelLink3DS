#include "mesh_jobs.hpp"
#include <cassert>
#include <thread>
#include <cstdio>
using namespace mc;
int main() {
    World world;
    assert(world.set_block(1,1,1,1));
    MeshJobQueue q(2,1,65536);
    MeshJob j1{capture_section_mesh(world,{0,0,0}),1};
    assert(j1.snapshot.valid());
    assert(q.submit(std::move(j1)));
    MeshJob work;
    assert(q.take(work));assert(work.generation==1);
    // Original snapshot does not change while owner applies block update.
    assert(world.set_block(1,1,1,0));
    assert(build_snapshot_mesh(work.snapshot).faces==6);
    assert(q.submit({capture_section_mesh(world,{0,0,0}),2}));
    auto res=MeshResult{work.snapshot.pos,work.generation,build_snapshot_mesh(work.snapshot)};
    assert(q.complete(std::move(res))==MeshPublish::stale);
    assert(q.take(work)&&work.generation==2);
    assert(q.complete({work.snapshot.pos,work.generation,build_snapshot_mesh(work.snapshot)})==MeshPublish::published);
    MeshResult done;
    assert(q.pop(done)&&done.generation==2&&done.mesh.faces==0);
    assert(!q.pop(done));
    assert(world.set_block(1,1,1,1));
    assert(q.submit({capture_section_mesh(world,{0,0,0}),3}));
    // Worker uses only an independent snapshot, while main writes next world.
    std::thread worker([&]{
        MeshJob job;
        assert(q.take(job));
        auto mesh=build_snapshot_mesh(job.snapshot);
        assert(mesh.faces==6);
        assert(q.complete({job.snapshot.pos,job.generation,std::move(mesh)})==MeshPublish::published);
    });
    assert(world.set_block(2,1,1,1));
    worker.join();
    assert(q.pop(done)&&done.generation==3&&done.mesh.faces==6);
    assert(q.ready_bytes()==0);
    assert(q.submit({capture_section_mesh(world,{0,0,0}),4}));
    assert(q.take(work));q.cancel({0,0,0});
    assert(q.complete({work.snapshot.pos,work.generation,build_snapshot_mesh(work.snapshot)})==MeshPublish::stale);
    q.stop();assert(!q.submit({capture_section_mesh(world,{0,0,0}),5}));
    MeshJobQueue tiny(1,1,1);
    assert(tiny.submit({capture_section_mesh(world,{0,0,0}),9}));
    assert(tiny.take(work));assert(tiny.complete({work.snapshot.pos,work.generation,build_snapshot_mesh(work.snapshot)})==MeshPublish::over_budget);
    assert(!tiny.pop(done));
    puts("PASS immutable section mesh jobs (coalescing, concurrent snapshot, bounds, stale generations)");
}
