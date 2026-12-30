# M6 bounded mesh work prioritization
M5 physical final 600s v17: 18.068 submitted FPS, peak sampled GPU61.347ms, 1,588,110 submitted source vertices, geometry cap50,331,648B and final845/1183 current/205/318 visible resolved. Actual bottleneck includes GPU work/cap, not CPU candidate scanning alone. This helper targets owner-side selection overhead and earlier relevant work; no claim it resolves GPU bottleneck.

`choose_mesh_work(dirty,region,camera,policy)` enumerates ordered X/Y slabs and skips outside Z ranges using the SectionPos ordering. It accepts inclusive fixed target region including benchmark union. Returns iterator and visited/eligible counts, never erases or changes requested radius. Legacy policy prefer_visible=true,near_first=false,predicted=null yields existing view-first/distance tie behavior in tested bounded boxes. Optional near_first gives <=32-block AABB distance highest tier, then current frustum, then predicted frustum, then all remaining target. Predicted camera supplied by caller, independent of fixed coverage. No geometry omitted or evicted. Main owner must keep deferred/inflight state separate, validate generation, preserve GPU fence and track actual resident coverage; this helper does not perform GPU operations.

Host UBSan dense 17x17x24 source set (6936 sections): 60 changing camera/region samples at each radius exactly matched exhaustive legacy selection and exact eligible count. Predicted priority drained every eligible section and left all out-of-region intact.

| Radius | indexed visits | baseline visits | total eligible | drained fixed center |
|---|---:|---:|---:|---:|
|4|37800|416160|34020|567|
|6|76284|416160|70980|1183|
|8|113484|416160|108388|2023|

Host timings across60 samples (no physical claim): r4 2.973ms indexed vs2.419ms scan (regression despite fewer visits); r6 2.251 vs3.015; r8 1.666 vs1.991. Timing includes different iteration overhead, concurrent host tasks/UBSan; measured candidate visits are deterministic stronger evidence. Test strict ARM object compile. Prefer r6/8 dense streaming opt-in and measure main frame time; no reason to force r4 if slower.
