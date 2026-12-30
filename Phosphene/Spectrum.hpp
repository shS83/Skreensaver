#pragma once
#include <algorithm>
#include <array>
#include <complex>
// 2048 samples at 48 kHz. Log-spaced peak bins feed the scene's 16 columns.
struct Spectrum {
 static constexpr int N=2048;
 using C=std::complex<float>;
 std::array<C,N> work;
 std::array<C,N/2> roots;
 std::array<float,N> window;
 std::array<float,16> bands{};
 Spectrum(){
  for(int i=0;i<N/2;++i)roots[i]=std::polar(1.f,-6.283185307f*i/N);
  for(int i=0;i<N;++i)window[i]=.5f-.5f*std::cos(6.283185307f*i/(N-1));
 }
 void update(const std::array<float,4096>& x,std::array<float,512>& out,float dt){
  for(int i=0,j=0;i<N;++i){
   work[j]=x[N+i]*window[i];
   int bit=N/2;
   while(bit&&(j&bit)){j^=bit;bit>>=1;}
   j|=bit;
  }
  for(int n=2;n<=N;n*=2)for(int start=0;start<N;start+=n)
   for(int k=0;k<n/2;++k){
    auto a=work[start+k],b=work[start+k+n/2]*roots[k*(N/n)];
    work[start+k]=a+b;work[start+k+n/2]=a-b;
   }
  constexpr int edges[]={1,3,5,7,10,14,20,28,40,56,80,113,160,226,320,480,768};
  for(int i=0;i<16;++i){
   float power=0;
   for(int j=edges[i];j<edges[i+1];++j)power=std::max(power,std::norm(work[j]));
   float a=std::clamp(std::log1p(std::sqrt(power)*.16f)/4.4f,0.f,1.f);
   bands[i]=std::max(a,bands[i]*std::exp(-dt*5));
   // setup() sums input until the next 24 Hz history row.
   float v=(.09f+2.7f*bands[i])*dt*24.f;
   std::fill_n(out.begin()+32*i,32,v);
  }
 }
};
