uniform sampler2D tex;
uniform float repeat; // number of repetitions in texture Y axis...

void main() {
  float Cr = gl_TexCoord[0].s;
  float Ci = gl_TexCoord[0].t;

  float Xr = Cr;
  float Xi = Ci;
  float Xrr = Xr*Xr;
  float Xii = Xi*Xi;  
  int iterations=63;
  while ((Xrr+Xii)<4.0) {
    Xi = 2.0*Xr*Xi+Ci;
    Xr = Xrr-Xii+Cr;    
    Xrr = Xr*Xr;
    Xii = Xi*Xi;
    if (--iterations == 0) break;
  }

  gl_FragColor = texture2D(tex, vec2(iterations==0 ? 0.01 : 0.5, float(iterations) * repeat / 64.0));  
}

