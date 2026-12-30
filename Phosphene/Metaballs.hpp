// Included inside VM. Keep field values in PUR3 memory: scripts sample and edit them.
struct Field {
 int w,h,d;
 Word* data;
 int index(int x,int y,int z) const {return x+w*(y+h*z);}
 float value(int i) const {return float(int32_t(data[i]));}
};
Field field(Word p){
 Word w=deref(p),h=deref(p+1),d=deref(p+2),base=deref(p+3);
 if(w<2||h<2||d<2||w>1024||h>1024||d>1024||uint64_t(w)*h*d>1048576)
  throw std::runtime_error("invalid volume dimensions");
 auto it=heap.upper_bound(base);
 if(it==heap.begin())throw std::runtime_error("invalid volume pointer");
 --it;
 size_t off=base-it->first;
 if(off+w*h*d>it->second.size())throw std::runtime_error("volume exceeds allocation");
 return {int(w),int(h),int(d),it->second.data()+off};
}
using MetaVertex=std::array<float,6>;
std::vector<MetaVertex> surface;
std::map<Word,int> radii;
Word surfaceOwner=0;
void polygonize(Field f){
 surface.clear();
 const int step[]={1,f.w,f.w*f.h};
 // Each cube face connects pairs of crossing edges. For a saddle,
 // connect around the positive corners consistently on both cubes.
 for(int z=0;z<f.d-1;z++)for(int y=0;y<f.h-1;y++)for(int x=0;x<f.w-1;x++){
  int base=f.index(x,y,z),mask=0,idx[8];
  float v[8];
  for(int i=0;i<8;i++){
   idx[i]=base+(i&1)+((i>>1)&1)*step[1]+(i>>2)*step[2];
   v[i]=f.value(idx[i]);
   if(v[i]>0)mask|=1<<i;
  }
  if(!mask||mask==255)continue;
  int adj[24][2],degree[24]={};
  MetaVertex verts[24];
  const int origin[]={x,y,z},dim[]={f.w,f.h,f.d};
  for(int a=0;a<3;a++)for(int i=0;i<8;i++){
   int j=i|(1<<a);
   if((v[i]>0)==(v[j]>0))continue;
   float t=v[i]/(v[i]-v[j]);
   auto& q=verts[8*a+i];
   float norm=0;
   for(int k=0;k<3;k++){
    auto gradient=[&](int c){
     int r=origin[k]+((c>>k)&1);
     return (f.value(idx[c]-(r?step[k]:0))-f.value(idx[c]+(r+1<dim[k]?step[k]:0)))
             *((r&&r+1<dim[k])?0.5f:1.f);
    };
    q[k]=gradient(i)*(1-t)+gradient(j)*t;
    q[k+3]=origin[k]+((i>>k)&1)+(a==k?t:0.f);
    norm+=q[k]*q[k];
   }
   if(norm>1e-12f){float inv=1/std::sqrt(norm);for(int k=0;k<3;k++)q[k]*=inv;}
   else q[a]=v[i]>0?1.f:-1.f;
  }
  auto link=[&](int a,int b){adj[a][degree[a]++]=b;adj[b][degree[b]++]=a;};
  for(int a=0;a<3;a++)for(int side=0;side<2;side++){
   int b=(a+1)%3,c=(a+2)%3,i=side<<a;
   int corners[]={i,i+(1<<b),i+(1<<b)+(1<<c),i+(1<<c)};
   int e[]={8*b+i,8*c+corners[1],8*b+corners[3],8*c+i};
   int ids[4],n=0;
   for(int k=0;k<4;k++)if((v[corners[k]]>0)!=(v[corners[(k+1)%4]]>0))ids[n++]=e[k];
   if(n==2)link(ids[0],ids[1]);
   if(n==4)for(int k=0;k<4;k++)if(v[corners[k]]>0)link(e[k],e[(k+3)%4]);
  }
  for(int start=0;start<24;start++)if(degree[start]){
   int prev=start,cur=adj[start][0];
   degree[start]=0;
   while(cur!=start){
    degree[cur]=0;
    int next=adj[cur][adj[cur][0]==prev];
    if(next!=start){
     auto &a=verts[start],&b=verts[cur],&c=verts[next];
     float dot=0,area=0;
     for(int k=0;k<3;k++){
      int l=3+(k+1)%3,m=3+(k+2)%3;
      float cross=(b[l]-a[l])*(c[m]-a[m])-(b[m]-a[m])*(c[l]-a[l]);
      dot+=cross*(a[k]+b[k]+c[k]);area+=cross*cross;
     }
     if(area>1e-15f){
      if(surface.size()+3>131072)throw std::runtime_error("metaball mesh exceeds vertex limit");
      surface.push_back(a);surface.push_back(dot<0?c:b);surface.push_back(dot<0?b:c);
     }
    }
    prev=cur;cur=next;
   }
  }
 }
}
bool metaCall(const std::string& n){
 if(n=="V mbLookupCreate(*MetaBallLookup,I)"){
  Word r=pop(),p=pop();if(!r||r>64)throw std::runtime_error("lookup radius");
  radii[p]=int(r);
 }else if(n=="V mbLookupDestroy(*MetaBallLookup)")radii.erase(pop());
 else if(n=="V mbClear(*MetaBallVolume,I)"){
  Word value=pop();auto f=field(pop());std::fill_n(f.data,f.w*f.h*f.d,value);surfaceOwner=0;
 }else if(n=="I mbTriangleCount(*MetaBallVolume)"){
  Word p=pop();polygonize(field(p));surfaceOwner=p;
  // Despite the name, CVolume passes the result directly to vbCreate.
  stack.push_back(surface.size());
 }else if(n=="I mbTriangulateN3V3(*MetaBallVolume,*N3V3,I)"){
  Word cap=pop(),dst=pop(),p=pop();
  if(p!=surfaceOwner)polygonize(field(p));
  surfaceOwner=0;
  size_t count=std::min<size_t>(cap-cap%3,surface.size());
  auto& out=heap.at(dst);
  if(count*6>out.size())throw std::runtime_error("mesh output range");
  for(size_t i=0;i<count;i++)for(int k=0;k<6;k++)out[i*6+k]=std::bit_cast<Word>(surface[i][k]);
  stack.push_back(count);
  if(getenv("PUR3_META_TRACE"))std::cerr<<"[meta] vertices="<<count<<" capacity="<<cap<<"\n";
 }else{
  bool lookup=n=="V mbLookupBall(*MetaBallVolume,*MetaBallLookup,*Vector3,F,I)";
  bool disc=n=="V mbDisc(*MetaBallVolume,*Vector3,I,F,I)";
  if(!lookup&&!disc&&n!="V mbBall(*MetaBallVolume,*Vector3,F,I)")return false;
  Word flags=pop();float strength=std::bit_cast<float>(pop());
  int layer=disc?int(pop()):0;
  Word pos=pop();int r=lookup?radii.at(pop()):0;
  auto f=field(pop());surfaceOwner=0;
  float c[3];for(int i=0;i<3;i++)c[i]=std::bit_cast<float>(deref(pos+i));
  if(!std::isfinite(strength)||!std::isfinite(c[0]+c[1]+c[2]))throw std::runtime_error("invalid metaball");
  // Approximate compact inverse-square lookup. Discs affect a single XY slice.
  int dim[]={f.w,f.h,f.d},lo[3]={},hi[]={f.w,f.h,f.d};
  if(r)for(int i=0;i<3;i++){
   lo[i]=int(std::clamp(c[i]-r,0.f,float(dim[i])));
   hi[i]=int(std::clamp(c[i]+r+1,0.f,float(dim[i])));
  }
  if(disc){if(layer<0||layer>=f.d)return true;lo[2]=layer;hi[2]=layer+1;}
  for(int z=lo[2];z<hi[2];z++)for(int y=lo[1];y<hi[1];y++)for(int x=lo[0];x<hi[0];x++){
   float dx=x-c[0],dy=y-c[1],dz=disc?0:z-c[2],d2=dx*dx+dy*dy+dz*dz;
   if(r&&d2>=r*r)continue;
   double delta=strength/std::max(0.125f,d2);
   if(r)delta=65536.0*strength*(1.0/(0.25+d2)-1.0/(0.25+r*r));
   int i=f.index(x,y,z);
   f.data[i]=Word(int32_t(std::clamp(double(int32_t(f.data[i]))+delta,-2147483648.,2147483647.)));
  }
  (void)flags;
 }
 return true;
}
