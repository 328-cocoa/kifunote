// SPDX-License-Identifier: GPL-3.0-only
//
// 棋譜 Note のbook の経路とうみがめ数を数えるプログラム
// Copyright (C) 328-cocoa
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation, version 3.
// This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without
// even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
// See LICENSE.txt for the full text of the license.
//
// 作り方は engine_build.sh。できる WebAssembly は、index.html の CT_WASM に base64 で入っているものと同じ。

// 棋譜 Note: book の経路（完全・不完全）を数える WASM。盤は P=手番側 / O=相手側（bit sq = row*8+col）
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64; typedef double f64;
#define X(n) __attribute__((export_name(n)))
extern u8 __heap_base;
X("base") u32 base(void){return ((u32)&__heap_base+15)&~15u;}
// ---- 盤 ----
#define NA 0xfefefefefefefefeull
#define NH 0x7f7f7f7f7f7f7f7full
static inline u64 mv1(u64 P,u64 O,int s){ // O は端の列を除いたもの
  u64 l=O&(P<<s),r=O&(P>>s); l|=O&(l<<s); r|=O&(r>>s); u64 a=O&(O<<s),b=O&(O>>s);
  l|=a&(l<<(2*s)); r|=b&(r>>(2*s)); l|=a&(l<<(2*s)); r|=b&(r>>(2*s)); return (l<<s)|(r>>s);}
static u64 moves(u64 P,u64 O){u64 I=O&0x7e7e7e7e7e7e7e7eull; return (mv1(P,I,1)|mv1(P,O,8)|mv1(P,I,7)|mv1(P,I,9))&~(P|O);}
static inline u64 fl(u64 P,u64 O,u64 m){
  u64 f=0,t,x;
  #define D(OP,S,M) t=0;x=(m OP S)&(M)&O;while(x){t|=x;x=(x OP S)&(M);if(x&P){f|=t;break;}x&=O;}
  D(<<,1,NA) D(>>,1,NH) D(<<,8,~0ull) D(>>,8,~0ull) D(<<,9,NA) D(>>,9,NH) D(<<,7,NH) D(>>,7,NA)
  return f;}
static inline u64 mir(u64 x){x=((x>>1)&0x5555555555555555ull)|((x&0x5555555555555555ull)<<1);x=((x>>2)&0x3333333333333333ull)|((x&0x3333333333333333ull)<<2);return ((x>>4)&0x0f0f0f0f0f0f0f0full)|((x&0x0f0f0f0f0f0f0f0full)<<4);}
static inline u64 tr(u64 x){u64 t;t=0x0f0f0f0f00000000ull&(x^(x<<28));x^=t^(t>>28);t=0x3333000033330000ull&(x^(x<<14));x^=t^(t>>14);t=0x5500550055005500ull&(x^(x<<7));return x^t^(t>>7);}
static u64 CP,CO; // canon の結果
static inline void canon(u64 P,u64 O){
  u64 p[4]={P,mir(P)},bp,bo;p[2]=__builtin_bswap64(p[0]);p[3]=__builtin_bswap64(p[1]);bp=p[0];
  u64 q[4];for(int i=0;i<4;i++){q[i]=tr(p[i]);if(p[i]<bp)bp=p[i];if(q[i]<bp)bp=q[i];}
  u64 o[4];o[0]=O;o[1]=mir(O);o[2]=__builtin_bswap64(O);o[3]=__builtin_bswap64(o[1]);bo=~0ull;
  for(int i=0;i<4;i++){if(p[i]==bp&&o[i]<bo)bo=o[i];if(q[i]==bp){u64 y=tr(o[i]);if(y<bo)bo=y;}}
  CP=bp;CO=bo;}
static inline u32 bkhash(u64 P,u64 O){u32 a=P>>32,b=P,c=O>>32,d=O;return (a*0x9E3779B1u)^((b^(b>>15))*0x85EBCA77u)^(c*0xC2B2AE3Du)^((d^(d>>13))*0x27D4EB2Fu)^(a>>17);}
static inline u64 h64(u64 P,u64 O){u64 h=P*0x9E3779B97F4A7C15ull;h^=h>>32;h=(h^O)*0xD6E8FEB86659FD93ull;h^=h>>29;h*=0xBF58476D1CE4E5B9ull;return h^(h>>32);}
static inline int pc(u64 x){return __builtin_popcountll(x);}
// ---- 索引づくり: 鍵 → 石の数・区画・印（印 48bit ＋ 区画 12bit で見分ける）。plan=1 はバイトごとに並べ替えた形 ----
// vp/lp = 評価値と Lv（lp が 0 なら Lv 60 あつかい）
X("ixadd") u32 ixadd(const u8*k,u32 n,u32 plan,u32 at,u8*D,u16*B,u32*H,u16*G,u8*V,signed char*L,const u8*vp,const signed char*lp){
  for(u32 i=0;i<n;i++){u32 w[4];
    if(plan) for(int j=0;j<4;j++) w[j]=k[(4*j)*n+i]|k[(4*j+1)*n+i]<<8|k[(4*j+2)*n+i]<<16|(u32)k[(4*j+3)*n+i]<<24;
    else for(int j=0;j<4;j++) w[j]=((const u32*)k)[i*4+j];
    if(!(w[0]|w[1]|w[2]|w[3])) continue;
    u64 P=(u64)w[0]<<32|w[1],O=(u64)w[2]<<32|w[3],h=h64(P,O);
    D[at]=pc(P|O);B[at]=bkhash(P,O)>>20;H[at]=(u32)h;G[at]=h>>48;V[at]=vp[i];L[at]=lp?lp[i]:60;at++;}
  return at;}
// from 以降の重複をまとめる（Lv の高いほう・同じなら先のほう。本体の bookAt と同じ）
X("ixdedup") u32 ixdedup(u32 from,u32 n,u8*D,u16*B,u32*H,u16*G,u8*V,signed char*L,u32*t,u32 cap){
  for(u32 i=0;i<cap;i++)t[i]=0;u32 w=from;
  for(u32 i=from;i<n;i++){u32 x=((u64)H[i]*cap)>>32,j;
    while((j=t[x])&&(H[--j]!=H[i]||G[j]!=G[i]||B[j]!=B[i]))if(++x==cap)x=0;
    if(t[x]){j=t[x]-1;if(L[i]>L[j]){L[j]=L[i];V[j]=V[i];}continue;}
    D[w]=D[i];B[w]=B[i];H[w]=H[i];G[w]=G[i];V[w]=V[i];L[w]=L[i];t[x]=++w;}
  return w;}
// 石の数ごとに並べる（同じ石の数の中は元の順）
X("ixsort") void ixsort(u32 n,const u8*D,const u16*B,const u32*H,const u16*G,const u8*V,u32*off,u16*b2,u32*h2,u16*g2,u8*v2){
  for(int i=0;i<66;i++)off[i]=0;for(u32 i=0;i<n;i++)off[D[i]+1]++;for(int i=0;i<65;i++)off[i+1]+=off[i];
  u32 p[66];for(int i=0;i<66;i++)p[i]=off[i];
  for(u32 i=0;i<n;i++){u32 j=p[D[i]]++;b2[j]=B[i];h2[j]=H[i];g2[j]=G[i];v2[j]=V[i];}}
// ---- 数える ----
typedef struct{u32 h,a,id;}Slot; // a=(区画<<16|印の上)+1、0 は空き。id=0 はまだ通っていない
static Slot*T;static u32 cap;static u32 nn;static u8*ep;
X("tbinit") void tbinit(Slot*t,u32 c){T=t;cap=c;u64*z=(u64*)t;u32 m=(c*12u+7)/8;for(u32 i=0;i<m;i++)z[i]=0;}
static inline Slot*look(u32 h,u32 a){u32 i=((u64)h*cap)>>32;for(;;){Slot*s=T+i;if(!s->a||(s->a==a&&s->h==h))return s;if(++i==cap)i=0;}}
// cnt があれば区画ごとの件数、なければ bu に1件ずつの区画
X("tbadd") void tbadd(u32 n,const u32*h,const u16*g,const u32*cnt,u32 b0,const u16*bu){
  u32 b=b0,left=cnt?cnt[0]:0,ci=0;
  for(u32 i=0;i<n;i++){if(cnt){while(!left){left=cnt[++ci];b++;}left--;}else b=bu[i];
    u32 a=(b<<16|g[i])+1;Slot*s=look(h[i],a);if(!s->a){s->a=a;s->h=h[i];}}}
X("lvinit") void lvinit(void){nn=0;}
X("epset") void epset(u8*p){ep=p;}
X("epget") u8*epget(void){return ep;}
// cur の from..to を広げる。出力: 節ごとに [葉あり<<7|子の数] と子の列（0=新しい局面、それ以外=戻り幅）
X("expand") u32 expand(const u64*cur,u32 from,u32 to,u64*nxt){
  u8*e=ep;
  for(u32 i=from;i<to;i++){u64 P=cur[i*2],O=cur[i*2+1],m=moves(P,O);u8*hd=e++;u32 k=0,un=!m;
    while(m){u64 b=m&-m;m^=b;u64 f=fl(P,O,b),p2=O&~f,o2=P|f|b;
      if(moves(p2,o2))canon(p2,o2);else if(moves(o2,p2))canon(o2,p2);else{un=1;continue;}
      u64 h=h64(CP,CO);u32 a=((bkhash(CP,CO)>>20)<<16|(u32)(h>>48))+1;Slot*s=look((u32)h,a);
      if(!s->a){un=1;continue;}
      k++;if(!s->id){nxt[nn*2]=CP;nxt[nn*2+1]=CO;s->id=++nn;*e++=0;}
      else{u32 d=nn-(s->id-1);while(d>127){*e++=d|128;d>>=7;}*e++=d;}}
    *hd=un<<7|k;}
  ep=e;return nn;}
// 索引をふるいにかける: 子の局面の印をビットの表 F（2^26 個）に付け、索引のうち F に当たったものだけ表に入れる（まぎれこみは害がない）
static u8 PB[4096];
static inline u32 bfi(u32 h,u32 a){return (h^a*0x9E3779B1u)>>6;}
X("bfclr") void bfclr(u64*F){for(u32 i=0;i<1u<<20;i++)F[i]=0;for(int i=0;i<4096;i++)PB[i]=0;}
X("bfexp") void bfexp(const u64*cur,u32 from,u32 to,u8*F){
  for(u32 i=from;i<to;i++){u64 P=cur[i*2],O=cur[i*2+1],m=moves(P,O);
    while(m){u64 b=m&-m;m^=b;u64 f=fl(P,O,b),p2=O&~f,o2=P|f|b;
      if(moves(p2,o2))canon(p2,o2);else if(moves(o2,p2))canon(o2,p2);else continue;
      u64 h=h64(CP,CO);u32 bu=bkhash(CP,CO)>>20,x=bfi((u32)h,(bu<<16|(u32)(h>>48))+1);F[x>>3]|=1<<(x&7);PB[bu]=1;}}}
// 当たったものを ho/go/bo の at 番目から足す。lim を超えたら ~0
X("bffil") u32 bffil(u32 n,const u32*h,const u16*g,const u32*cnt,u32 b0,const u16*bu,const u8*F,u32*ho,u16*go,u16*bo,u32 at,u32 lim){
  u32 b=b0,left=cnt?cnt[0]:0,ci=0;
  for(u32 i=0;i<n;i++){if(cnt){while(!left){left=cnt[++ci];b++;}left--;}else b=bu[i];
    if(!PB[b])continue;u32 x=bfi(h[i],(b<<16|g[i])+1);if(!(F[x>>3]>>(x&7)&1))continue;
    if(at>=lim)return ~0u;ho[at]=h[i];go[at]=g[i];bo[at]=b;at++;}
  return at;}
// 1段ぶんを足し上げる: ch=子の段の [完全,不完全]、out=この段
X("sum") void sum(const u8*e,u32 n,const f64*ch,f64*out,u32 comp){
  u32 seen=0;
  for(u32 i=0;i<n;i++){u8 hd=*e++;f64 c=0,q=0;
    for(u32 k=hd&127;k;k--){u32 d=0,sh=0;u8 x;do{x=*e++;d|=(u32)(x&127)<<sh;sh+=7;}while(x&128);
      u32 id=d?seen-d:seen++;c+=ch[id*2];q+=ch[id*2+1];}
    if(hd&128){if(comp)c++;else q++;}
    out[i*2]=c;out[i*2+1]=q;}}
// ---- 1段の局面がとても多いとき: 子の段を区画の範囲 q0..q1 ごとに区切って数える（表に入れるのは、いまの範囲だけ） ----
// 範囲の中の索引だけを表に入れ、入れた数を返す。lim を超えたら ~0
X("tbaddr") u32 tbaddr(u32 n,const u32*h,const u16*g,const u32*cnt,u32 b0,const u16*bu,u32 q0,u32 q1,u32 at,u32 lim){
  u32 b=b0,left=cnt?cnt[0]:0,ci=0;
  for(u32 i=0;i<n;i++){if(cnt){while(!left){left=cnt[++ci];b++;}left--;}else b=bu[i];
    if(b<q0)continue;if(b>=q1){if(cnt)break;continue;}
    u32 a=(b<<16|g[i])+1;Slot*s=look(h[i],a);if(!s->a){if(at>=lim)return ~0u;at++;s->a=a;s->h=h[i];}}
  return at;}
// expand と同じ。子のうち範囲の中のものだけを書き、「葉あり」は un（1局面1ビット）に足していく。新しい局面の鍵は、毎回 nxt の頭から書く
X("expandr") u32 expandr(const u64*cur,u32 n,u64*nxt,u8*un,u32 q0,u32 q1){
  u8*e=ep;u64*w=nxt;
  for(u32 i=0;i<n;i++){u64 P=cur[i*2],O=cur[i*2+1],m=moves(P,O);u8*hd=e++;u32 k=0,u=!m;
    while(m){u64 b=m&-m;m^=b;u64 f=fl(P,O,b),p2=O&~f,o2=P|f|b;
      if(moves(p2,o2))canon(p2,o2);else if(moves(o2,p2))canon(o2,p2);else{u=1;continue;}
      u32 bu=bkhash(CP,CO)>>20;if(bu<q0||bu>=q1)continue;
      u64 h=h64(CP,CO);Slot*s=look((u32)h,(bu<<16|(u32)(h>>48))+1);
      if(!s->a){u=1;continue;}
      k++;if(!s->id){*w++=CP;*w++=CO;s->id=++nn;*e++=0;}
      else{u32 d=nn-(s->id-1);while(d>127){*e++=d|128;d>>=7;}*e++=d;}}
    *hd=k;un[i>>3]|=u<<(i&7);}
  ep=e;return nn;}
// expandr の記録から、子の数を out に足す。続きから読めるように、読み終わった場所を返す
static u32 sseen;
X("suminit") void suminit(void){sseen=0;}
X("sumr") const u8*sumr(const u8*e,u32 n,const f64*ch,f64*out){
  for(u32 i=0;i<n;i++){f64 c=0,q=0;
    for(u32 k=*e++;k;k--){u32 d=0,sh=0;u8 x;do{x=*e++;d|=(u32)(x&127)<<sh;sh+=7;}while(x&128);
      u32 id=d?sseen-d:sseen++;c+=ch[id*2];q+=ch[id*2+1];}
    out[i*2]+=c;out[i*2+1]+=q;}
  return e;}
// ---- うみがめ数: 先に子の局面を集め（小さい表）、索引を流して評価値を受け取り、条件に合う子だけへ進む ----
// 色は 0=黒番 1=白番。表の鍵には色も入れる（1<<30）
static Slot*Q;static u32 qcap,nq,nte,qcol;// PB = 子の局面がある区画（上で宣言）
X("ubuck") u8*ubuck(void){return PB;}
X("ucnt") u32 ucnt(const u64*cur,u32 from,u32 to){u32 c=0;for(u32 i=from;i<to;i++)c+=pc(moves(cur[i*2],cur[i*2+1]));return c;}
static inline Slot*qlook(u32 h,u32 a){u32 i=((u64)h*qcap)>>32;for(;;){Slot*s=Q+i;if(!s->a||(s->a==a&&s->h==h))return s;if(++i==qcap)i=0;}}
X("uexp") u32 uexp(const u64*cur,const u8*col,u32 from,u32 to,Slot*q,u32 cap,u64*QK,u8*QC,u8*QV,u32*QID,u32*TE,u8*TC){
  Q=q;qcap=cap;u32*z=(u32*)q;for(u32 i=0;i<cap*3;i++)z[i]=0;for(int i=0;i<4096;i++)PB[i]=0;nq=nte=qcol=0;
  for(u32 i=from;i<to;i++){u64 P=cur[i*2],O=cur[i*2+1],m=moves(P,O);u32 k=0;
    while(m){u64 b=m&-m;m^=b;u64 f=fl(P,O,b),p2=O&~f,o2=P|f|b;u32 ps=0;
      if(moves(p2,o2))canon(p2,o2);else if(moves(o2,p2)){canon(o2,p2);ps=1;}else continue;
      u32 c=ps?col[i]:!col[i],bu=bkhash(CP,CO)>>20;u64 h=h64(CP,CO);u32 a=((bu<<16|(u32)(h>>48))+1)|c<<30;Slot*s=qlook((u32)h,a);
      if(!s->a){s->a=a;s->h=(u32)h;s->id=nq;QK[nq*2]=CP;QK[nq*2+1]=CO;QC[nq]=c;QV[nq]=127;QID[nq]=0;nq++;PB[bu]=1;qcol|=1<<c;}
      TE[nte++]=s->id<<1|ps;k++;}
    TC[i-from]=k;}
  return nq;}
static inline void hit(u32 h,u32 a,u8 v,u8*QV){for(u32 c=0;c<2;c++)if(qcol>>c&1){Slot*s=qlook(h,a|c<<30);if(s->a&&QV[s->id]==127)QV[s->id]=v;}}
X("uprobe") void uprobe(u32 n,const u32*h,const u16*g,const u8*v,const u32*cnt,u32 nb,u32 b0,const u16*bu,u8*QV){
  if(!cnt){for(u32 i=0;i<n;i++)if(PB[bu[i]])hit(h[i],((u32)bu[i]<<16|g[i])+1,v[i],QV);return;}
  for(u32 b=0,i=0;b<nb;b++){u32 e=i+cnt[b];if(PB[b0+b])for(;i<e;i++)hit(h[i],((b0+b)<<16|g[i])+1,v[i],QV);i=e;}}
static u32 uadd(u64 P,u64 O,u32 c,u64*nxt,u8*nc,u32 lim){u64 h=h64(P,O);u32 a=(((bkhash(P,O)>>20)<<16|(u32)(h>>48))+1)|c<<30;Slot*s=look((u32)h,a);
  if(!s->a){if(nn>=lim)return 0;s->a=a;s->h=(u32)h;nxt[nn*2]=P;nxt[nn*2+1]=O;nc[nn]=c;s->id=++nn;}return s->id;}
X("useed") u32 useed(const u64*k,u32 c,u64*nxt,u8*nc,u32 lim){return uadd(k[0],k[1],c,nxt,nc,lim);}
// lb/lw = 黒・白の「評価値がこれ以上の手」（127 = 最善だけ）。出力: 節ごとに [子の数] と (戻り幅<<1|パス) の列
X("upick") u32 upick(u32 n,const u8*col,const u64*QK,const u8*QC,const u8*QV,u32*QID,const u32*TE,const u8*TC,u64*nxt,u8*nc,int lb,int lw,u32 lim){
  u8*e=ep;const u32*t=TE;
  for(u32 i=0;i<n;i++){u32 k=TC[i],o=0;int L=col[i]?lw:lb,best=-999;u8*hd=e++;
    for(u32 j=0;j<k;j++){int v=(signed char)QV[t[j]>>1];if(v==127)continue;if(!(t[j]&1))v=-v;if(v>best)best=v;}
    if(L==127)L=best; // 最善だけ
    if(best!=-999&&best>=L)for(u32 j=0;j<k;j++){u32 q=t[j]>>1,ps=t[j]&1;int v=(signed char)QV[q];if(v==127)continue;if(!ps)v=-v;if(v<L)continue;
      u32 was=nn,id=QID[q];if(!id){id=uadd(QK[q*2],QK[q*2+1],QC[q],nxt,nc,lim);if(!id)return ~0u;QID[q]=id;}
      u32 d=(id==was+1?0:was-(id-1))<<1|ps;while(d>127){*e++=d|128;d>>=7;}*e++=d;o++;}
    *hd=o;t+=k;}
  ep=e;return nn;}
// 1段ぶんを決める: [手番側, 相手側]。手番側は少ないほう、相手側は足し算
X("usum") void usum(const u8*e,u32 n,const f64*ch,f64*out){u32 seen=0;
  for(u32 i=0;i<n;i++){u32 k=*e++;f64 m=1,o=1;if(k){m=__builtin_inf();o=0;}
    for(;k;k--){u32 d=0,sh=0;u8 x;do{x=*e++;d|=(u32)(x&127)<<sh;sh+=7;}while(x&128);u32 ps=d&1;d>>=1;
      u32 id=d?seen-d:seen++;f64 a=ch[id*2+!ps],b=ch[id*2+ps];if(a<m)m=a;o+=b;}
    out[i*2]=m;out[i*2+1]=o;}}
// ---- deflate（raw）をほどく。鍵の部分（max バイト）まで出したら終わり ----
static const u8*ip,*ie;static u64 bb;static int bn;static int bad;
static inline void fill(void){while(bn<=56){if(ip<ie)bb|=(u64)*ip++<<bn;else if(bn<=0){bad=1;return;}else if(ip>=ie)break;bn+=8;}}
static inline u32 bits(int n){if(bn<n)fill();u32 r=bb&((1ull<<n)-1);bb>>=n;bn-=n;if(bn<0)bad=1;return r;}
typedef struct{u16 fast[1024];u16 cnt[16],sym[288];}Huff; // fast = sym<<4|len
static Huff HL,HD;
static int mk(Huff*h,const u8*len,int n){u16 of[16],nx[16];for(int i=0;i<16;i++)h->cnt[i]=0;for(int i=0;i<n;i++)h->cnt[len[i]]++;h->cnt[0]=0;
  of[1]=0;u32 code=0;nx[0]=0;for(int i=1;i<16;i++){if(i<15)of[i+1]=of[i]+h->cnt[i];code=(code+(i>1?h->cnt[i-1]:0))<<1;nx[i]=code;if(code+h->cnt[i]>(1u<<i))return -1;}
  for(int i=0;i<1024;i++)h->fast[i]=0;
  for(int i=0;i<n;i++){int l=len[i];if(!l)continue;h->sym[of[l]++]=i;u32 c=nx[l]++;if(l<=10){u32 r=0;for(int j=0;j<l;j++)r|=((c>>j)&1)<<(l-1-j);for(;r<1024;r+=1u<<l)h->fast[r]=i<<4|l;}}
  return 0;}
static inline int dec(Huff*h){if(bn<15)fill();u32 f=h->fast[bb&1023];if(f){int l=f&15;bb>>=l;bn-=l;if(bn<0)bad=1;return f>>4;}
  int code=0,first=0,idx=0;for(int l=1;l<16;l++){code|=(bb>>(l-1))&1;int c=h->cnt[l];if(code-c<first){bb>>=l;bn-=l;if(bn<0)bad=1;return h->sym[idx+code-first];}idx+=c;first=(first+c)<<1;code<<=1;}
  bad=1;return -1;}
static const u16 LB[]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258},DB[]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
static const u8 LE[]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0},DE[]={0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13},OR[]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
X("inflate") int inflate(const u8*src,u32 n,u8*dst,u32 max){
  ip=src;ie=src+n;bb=0;bn=0;bad=0;u32 o=0;u8 len[320];
  for(;;){u32 fin=bits(1),ty=bits(2);if(bad)return -1;
    if(ty==0){int dr=bn&7;bb>>=dr;bn-=dr;u32 l=bits(16),nl=bits(16);if(bad||(l^0xffff)!=nl)return -2;while(l--){if(o>=max)return o;dst[o++]=bits(8);if(bad)return -1;}}
    else if(ty==3)return -3;
    else{
      if(ty==1){int i=0;for(;i<144;i++)len[i]=8;for(;i<256;i++)len[i]=9;for(;i<280;i++)len[i]=7;for(;i<288;i++)len[i]=8;mk(&HL,len,288);for(i=0;i<30;i++)len[i]=5;mk(&HD,len,30);}
      else{int hl=bits(5)+257,hd=bits(5)+1,hc=bits(4)+4,i=0;if(hl>286||hd>30)return -4;for(int j=0;j<19;j++)len[j]=0;for(int j=0;j<hc;j++)len[OR[j]]=bits(3);if(bad||mk(&HL,len,19))return -4;
        while(i<hl+hd){int s=dec(&HL);if(bad)return -4;if(s<16){len[i++]=s;continue;}int v=0,r;if(s==16){if(!i)return -4;v=len[i-1];r=3+bits(2);}else if(s==17)r=3+bits(3);else r=11+bits(7);if(i+r>hl+hd)return -4;while(r--)len[i++]=v;}
        if(mk(&HD,len+hl,hd)||mk(&HL,len,hl))return -5;}
      for(;;){int s=dec(&HL);if(bad)return -1;
        if(s<256){if(o>=max)return o;dst[o++]=s;}
        else if(s==256)break;
        else{s-=257;if(s>28)return -6;u32 l=LB[s]+bits(LE[s]);int d=dec(&HD);if(bad||d>29)return -7;u32 ds=DB[d]+bits(DE[d]);if(bad||ds>o)return -8;
          if(o+l>max)l=max-o;for(;l;l--,o++)dst[o]=dst[o-ds];if(o>=max)return o;}}}
    if(o>=max||fin)return o;}}
