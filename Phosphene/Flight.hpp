#pragma once
// Separate the camera clock from audio amplitude and simulation time.
inline constexpr float CAMERA_SPEED_MULTIPLIER = 0.4f;
struct Flight {
 using V=std::array<float,3>;
 float rate=CAMERA_SPEED_MULTIPLIER,cruise=0,envelope=0;
 double clock=0;
 bool tunnel=false,flock=false,rendering=false;
 std::string scene;
 explicit Flight(const std::string& name):scene(name){
  if(const char* s=std::getenv("CAMERA_SPEED")){
   char* end=nullptr;float k=std::strtof(s,&end);
   if(end!=s&&!*end&&std::isfinite(k))rate=std::clamp(k,.25f,3.f);
  }
  flock=name=="reflected_boid";
  tunnel=name=="fire_tubes"||name=="twin_stream"||name=="biotunnel2"||
         name=="biotunnel3"||name=="biotunnelmix"||name=="chained"||
         name=="infectious"||name=="tex_tunnel"||name=="simple_tunnel"||
         name=="cubic_tunnel";
  if(flock)cruise=2.65f;
  else if(name=="cube_field")cruise=2.9f;
  else if(name=="fire_tubes")cruise=5.55f;
  else if(name=="twin_stream")cruise=4.625f;
  else if(name=="tex_tunnel")cruise=3.6f;
  else if(tunnel)cruise=name=="cubic_tunnel"?3.8f:1.85f;
 }
 int substeps(float dt,float speed)const{
  if(!tunnel)return 1;
  // Number of tunnel sections per unit of the PUR3 sync clock.
  float sections=6;
  if(scene=="fire_tubes")sections=4;
  if(scene=="tex_tunnel"||scene=="twin_stream")sections=3;
  if(scene=="biotunnel2"||scene=="simple_tunnel"||scene=="cubic_tunnel")sections=.5f;
  return std::max(1,int(std::ceil(dt*speed*sections)));
 }
 float update(double elapsed,float bass){
  double dt=std::clamp(elapsed,0.,.1);
  envelope+=(bass-envelope)*(1-std::exp(-float(dt)*4));
  clock+=dt*rate;
  return cruise*rate*(1+.32f*envelope);
 }
 void look(V& eye,V& target,V& up)const{
  float t=float(clock);
  if(!rendering){
   // The R5 jump camera is composed on top of the route matrix.
   if(scene=="raytrace"){
    // Cruise along a gap between rows, rising above the spheres at each turn.
    float a=.40f*t,c=std::cos(a),s=std::sin(a);
    float high=s*s*s*s;
    eye={3.f+8.f*high*s,2.4f+23.f*high,20.f*s};
    target={eye[0]-s*(6.f-4.f*high),1.85f,eye[2]+10.f*c};
    up={0,1,0};
   }else if(tunnel||flock){
    eye={0,0,0};target={0,0,-1};up={0,1,0};
   }else if(scene=="metaflow"){
    eye={0,0,60};
    target={0,0,-100};up={0,1,0};
   }
   return;
  }
  if(scene=="biotunnel2"){
   // Each section is in local 32x32 XY coordinates. Preserve the script's
   // scrolling Z and place the camera beside the strands, looking inward.
   eye[0]=16+18.f*std::cos(.72f*t);
   eye[1]=16+18.f*std::sin(.72f*t);
   target={16,16,eye[2]+10};
   up={0,1,0};
  }else if(flock){
   // Advance along the current span without changing the flock simulation.
   float advance=.48f+.46f*std::sin(.67f*t-.9f);
   for(int i:{0,2}){
    float delta=target[i]-eye[i];
    eye[i]+=advance*delta;
    target[i]+=delta;
   }
   eye[1]=.48f*eye[1]+3.4f+1.4f*std::sin(.83f*t);
   target[1]=7.f;up={0,1,0};
  }else if(scene=="metaflow"){
   float a=t*.65f+.78f,e=.44f*std::sin(.93f*t);
   float r=std::hypot(eye[0]-target[0],eye[1]-target[1],eye[2]-target[2]);
   eye={target[0]+r*std::cos(e)*std::cos(a),target[1]+r*std::sin(e),
        target[2]+r*std::cos(e)*std::sin(a)};
   up={0,1,0};
  }
 }
};
