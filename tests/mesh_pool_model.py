import csv, collections, sys
scenes=collections.defaultdict(dict)
for _,scene,x,y,z,n in csv.reader(open(sys.argv[1])):
 scenes[scene][(int(x),int(y),int(z))]=int(n)
class Alloc:
 def __init__(self,cap,page):
  self.cap=cap-96000
  self.page=page
  self.maps={}
  self.pages={}
  self.counter=self.creates=self.releases=0
  self.peak_res=self.peak_act=self.peak_slack=0
  self.res=self.act=0
 def alloc(self,k,n):
  assert n%32==0 and k not in self.maps
  if not self.page:
   if self.resident()+n>self.cap:return False
   self.maps[k]=(-1,0,n);self.creates+=1;self.res+=n;self.act+=n
   self.observe();return True
  # choose globally best fit free range
  best=min(((rlen,p,off) for p,(plen,ranges) in self.pages.items() for off,rlen in ranges if rlen>=n),default=None)
  if best is None:
   page=max(n,self.page)
   # reclaim empty pages under pressure
   for p in list(self.pages):
    if self.resident()+page<=self.cap:break
    plen,ranges=self.pages[p]
    if ranges==[(0,plen)]:
     del self.pages[p];self.releases+=1;self.res-=plen
   available=self.cap-self.resident()
   if available<n:return False
   page=min(page,available)
   p=self.counter;self.counter+=1;self.creates+=1
   self.pages[p]=(page,[(0,page)]);self.res+=page
   best=(page,p,0)
  rlen,p,off=best
  plen,ranges=self.pages[p]
  ranges.remove((off,rlen))
  if rlen>n:ranges.append((off+n,rlen-n))
  self.maps[k]=(p,off,n);self.act+=n;self.observe();return True
 def free(self,k):
  p,off,n=self.maps.pop(k);self.act-=n
  if not self.page:self.releases+=1;self.res-=n;return
  plen,ranges=self.pages[p];ranges.append((off,n));ranges.sort()
  out=[]
  for a,b in ranges:
   if out and out[-1][0]+out[-1][1]==a:out[-1]=(out[-1][0],out[-1][1]+b)
   else:out.append((a,b))
  self.pages[p]=(plen,out);self.observe()
 def resident(self):return self.res
 def observe(self):
  r=self.resident();a=self.act
  self.peak_res=max(self.peak_res,r);self.peak_act=max(self.peak_act,a);self.peak_slack=max(self.peak_slack,r-a)
# Same camera/window, admit nearest first each step, retire out-of-window.
# Not physical frame timing and not actual v12 visibility policy.
path=[(x,0) for x in range(-4,5)]+[(4,z) for z in range(1,5)]+[(x,4) for x in range(3,-5,-1)]+[(-4,z) for z in range(3,-1,-1)]
for scene,sizes in scenes.items():
 for radius in (4,6,8):
  for cap in (8,12,16):
   rows=[]
   for page in (0,65536,131072,262144):
    a=Alloc(cap*2**20,page);resolved=missing=0
    for cx,cz in path:
     want=[p for p in sizes if abs(p[0]-cx)<=radius and abs(p[2]-cz)<=radius]
     want.sort(key=lambda p:((p[0]-cx)**2+(p[2]-cz)**2,p))
     desired=set(want)
     for p in list(a.maps):
      if p not in desired:a.free(p)
     for p in want:
      if p not in a.maps:a.alloc(p,sizes[p])
     resolved+=sum(p in a.maps for p in want);missing+=sum(p not in a.maps for p in want)
    rows.append((page//1024,resolved,missing,a.creates,a.releases,a.peak_res,a.peak_slack))
   print(scene,radius,cap,rows)
