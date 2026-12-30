#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <cassert>
#include "Monitor.hpp"
int main(){
 Monitor a;
 int f[2];
 if(pipe2(f,O_NONBLOCK))return 1;
 a.fd=f[0];
 std::array<float,4096> mixed{};
 float pair[]={.5f,-.25f,-.75f,.5f};
 auto data=reinterpret_cast<unsigned char*>(pair);
 if(write(f[1],data,5)!=5)return 2;
 a.poll(mixed,1,.01);assert(a.pos==0&&a.tail==5);
 if(write(f[1],data+5,11)!=11)return 3;
 a.poll(mixed,1,.01);
 assert(a.pos==2&&a.tail==0);
 assert(a.stereo[0][0]==.5f&&a.stereo[1][0]==-.25f);
 assert(mixed[4094]==.125f&&mixed[4095]==-.125f);
 a.poll(mixed,1,.3);assert(mixed[4094]==0&&a.stereo[0][0]==0);
 close(f[1]);std::cout<<"PASS stereo, partial frames, mono mix and idle reset\n";
}
