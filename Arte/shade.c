// relevo visto de cima: sol com sombra macia + ceu com oclusao
#include <math.h>
#include <stdlib.h>
#include <string.h>
static inline float hs(const float*H,int w,int h,float x,float y){if(x<0||y<0||x>=w-1||y>=h-1)return -1e9f;int i=x,j=y;float a=x-i,b=y-j;const float*p=H+j*(long)w+i;return (p[0]*(1-a)+p[1]*a)*(1-b)+(p[w]*(1-a)+p[w+1]*a)*b;}
// H em px de saida; C rgb linear; G=1 chao que so recebe sombra; F=0 fora. out rgba float
void shade(const float*H,const float*C,const unsigned char*G,int w,int h,float k,float*out){
 float maxh=-1e9;for(long i=0;i<(long)w*h;i++)if(H[i]>maxh)maxh=H[i];
 float L[3]={-.50f,-.56f,.66f};{float n=sqrtf(L[0]*L[0]+L[1]*L[1]+L[2]*L[2]);for(int i=0;i<3;i++)L[i]/=n;}
 float hx=L[0]+0,hy=L[1]+0,hz=L[2]+1,hn=sqrtf(hx*hx+hy*hy+hz*hz);hx/=hn;hy/=hn;hz/=hn;
 #pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<h;y++){unsigned s=y*7919u+13u;for(int x=0;x<w;x++){long i=y*(long)w+x;float*o=out+i*4;if(H[i]<-1e8f){o[0]=o[1]=o[2]=o[3]=0;continue;}
  int x0=x>0?x-1:x,x1=x<w-1?x+1:x,y0=y>0?y-1:y,y1=y<h-1?y+1:y;float z=H[i];
  float a=H[y*(long)w+x0],b=H[y*(long)w+x1],c=H[y0*(long)w+x],d=H[y1*(long)w+x];if(a<-1e8f)a=z;if(b<-1e8f)b=z;if(c<-1e8f)c=z;if(d<-1e8f)d=z;
  float gx=(b-a)/(x1-x0?x1-x0:1),gy=(d-c)/(y1-y0?y1-y0:1);gx=fmaxf(-4,fminf(4,gx));gy=fmaxf(-4,fminf(4,gy));float nl=1/sqrtf(gx*gx+gy*gy+1),nx=-gx*nl,ny=-gy*nl,nz=nl;
  s=s*1664525u+1013904223u;float j=(s>>8)/16777216.f;
  float vis=0;const int N=10;for(int r=0;r<N;r++){float t=(r+j)/N,an=2.399963f*r+j*6.28f,rd=.27f*sqrtf(t);float lx=L[0]+rd*cosf(an),ly=L[1]+rd*sinf(an),lz=L[2],m=1/sqrtf(lx*lx+ly*ly),sl=lz*m;lx*=m;ly*=m;float st=1.6f*k,u=st*(1+j)*.6f,v=1;
   while(1){float zz=z+.5f*k+sl*u;if(zz>maxh)break;float q=hs(H,w,h,x+lx*u,y+ly*u);if(G[i]&&u>30*k)break;if(q>zz){if(G[i])v=u/(30*k);else v=0;break;}if(0){v=0;break;}if(q<-1e8f&&u>8*k)break;u+=st;st*=1.07f;}vis+=v;}vis/=N;
  float ao=0;const int M=8;for(int r=0;r<M;r++){float an=6.2832f*(r+j)/M,cx=cosf(an),cy=sinf(an),mx=0,st=1.3f*k,u=st;for(int q=0;q<11;q++){float t=hs(H,w,h,x+cx*u,y+cy*u);if(t>-1e8f){float e=(t-z-.3f*k)/u;if(e>mx)mx=e;}u+=st;st*=1.35f;}ao+=1-mx/sqrtf(1+mx*mx);}ao/=M;
  if(G[i]){float dk=1-(.55f*vis+.45f*ao);o[0]=.030f;o[1]=.014f;o[2]=.010f;o[3]=fminf(1,.86f*dk);continue;}
  float ndl=nx*L[0]+ny*L[1]+nz*L[2],wr=fmaxf(0,(ndl+.18f)/1.18f),sun=wr*(ndl>0?vis:vis*.5f)*1.02f,sky=.40f*ao*(.55f+.45f*nz);
  float sp=powf(fmaxf(0,nx*hx+ny*hy+nz*hz),26)*.075f*vis;const float*q=C+i*3;float bl=.10f*(1-ao);
  o[0]=q[0]*(sun*1.03f+sky*.98f+bl)+sp;o[1]=q[1]*(sun*.97f+sky+bl*.6f)+sp*.95f;o[2]=q[2]*(sun*.89f+sky*1.08f+bl*.5f)+sp*.85f;o[3]=1;}}
}
