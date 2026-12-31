#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""スペースシャトル初飛行（STS-1、コロンビア、1981 年 4 月 12〜14 日）の道と姿勢を作る。

  突入から着陸まで: NASA CR-3561（突入の軌道を記録から求め直した報告書）の数表 140 行（tools/sts1_entry.json。経過秒、緯度、
    経度、高さ m、対地速度 m/s、経路角、方位、機首の方位・縦揺れ・横揺れ）。着陸した後の高さは湖底の面に車輪が付くように決め直す
  軌道の上: 公開されている軌道要素（13 組）と、突入の数表から逆にたどった状態の両方に合うように、OMS-4 の後の状態・空気の抵抗・
    軌道離脱の噴射（計画 91.1 m/s）を最小二乗で解いた（ORB。軌道要素とのずれは最大で 約 80 km）。OMS-1〜4 の噴射は公表の速度の変化に近く
    なるように解いた（OMS）
  打ち上げ: 公表の重さと推力で 3 自由度の計算をし、固体ロケットの切り離しの高さ・速さ・角度と、主エンジンが止まる時の状態に合う
    縦揺れの表を解いた（ASC）
  上昇と軌道の上の姿勢は、計算した推力の向きと推定

assets/probes.bin の 1 本（make_probe_assets.py からも呼ぶ）と src/sts1_attitude.h を書き出す。numpy が要る
使い方: python3 tools/sts1_path.py
"""
import datetime, hashlib, json, math, os, struct, sys
import numpy as np
HERE=os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0,HERE)
import probes_codec  # noqa: E402
import vostok1_path as V  # noqa: E402（地球の重力・空気・座標の計算を使う）

NAME="Columbia STS-1"
JD0=2444706.5   # 1981-04-12 0 時（協定世界時）
DT=51.62        # 力学時 − 世界時（アプリの表に合わせる）
D=V.D; T0=43204.; MU=V.MU; TM=514.   # 離昇 12:00:04、主エンジンの停止 514 秒
P0=json.load(open(os.path.join(HERE,"sts1_entry.json")))
# 解いた値
ASC=[61.272715262189166, 1.004267477674339, -4.045667660915735, 82.61951727348273, 74.78435207316058, 67.03211388963216, 55.512007889930416, 38.682584406372946, 45.20828841687908, 35.16740699608613, 22.971221816138566, 12.518100885415693, 9.02602198696672, 14.798831205818319]   # 方位、推力の倍率、横の向き、縦揺れの表
OMS=[51.29994770521108, 13.136127176669847, -7.078741307785793, 44.63917891624134, 8.201459305835272, -2.688587372116561, 11.71151227332313, 14.254700582477938, 0.17950412482696904, 7.121581843904463, 8.940781715809376, -1.7567651272539753]   # OMS-1〜4 の速度の変化 m/s（進む向き・上・横）
ORB={"y4": [-4736.026460467669, -3089.353579814994, -3492.0194643301033, 2.293946511102402, -6.800895193061391, 2.9156050206330226], "beta": 49.94759742834449, "dv": [-81.66592750977941, -27.51907887124729, -30.331938048021225]}   # OMS-4 の後の状態、重さと抵抗の比、軌道離脱の噴射
OMS_T=[(634,720),(2642,2717),(22846,22886),(25532,25571)]

A_,B_=6378.166,6356.7843
def ecef(r):
    la,lo,h=r[1]*D,r[2]*D,r[3]/1000; e2=1-(B_/A_)**2; N=A_/math.sqrt(1-e2*math.sin(la)**2)
    p=np.array([(N+h)*math.cos(la)*math.cos(lo),(N+h)*math.cos(la)*math.sin(lo),(N*(1-e2)+h)*math.sin(la)])
    u=np.array([math.cos(la)*math.cos(lo),math.cos(la)*math.sin(lo),math.sin(la)]); e=np.array([-math.sin(lo),math.cos(lo),0]); n=np.cross(u,e); g,H=r[5]*D,r[6]*D
    return p,r[4]/1000*(u*math.sin(g)+math.cos(g)*(n*math.cos(H)+e*math.sin(H)))
def rot(f,t): a=V.gmst(t); c,s=math.cos(a),math.sin(a); return np.array([c*f[0]-s*f[1],s*f[0]+c*f[1],f[2]])
TT=lambda r:2*86400+63750+r[0]
def inert(r):
    p,v=ecef(r); t=TT(r); q=rot(p,t); return np.concatenate([q,rot(v,t)+V.W*np.array([-q[1],q[0],0])])
_H=V.H; _L=[math.log(x) for x in V.RHO]; _k=1.5*V.J2*MU*V.RE**2; _W=V.W
def _f(x,y,z,u,v,w,ib,ax,ay,az):
    r2=x*x+y*y+z*z; R=math.sqrt(r2); z2=z*z/r2; k=_k/(r2*r2*R); m=-MU/(r2*R); c=k*(1-5*z2); h=R-V.RE*(1-V.F*z2)
    i=1
    while i<len(_H)-1 and _H[i]<h: i+=1
    ro=math.exp(_L[i-1]+(_L[i]-_L[i-1])*(max(h,0)-_H[i-1])/(_H[i]-_H[i-1])) if h<400 else 0
    a=u+_W*y; b=v-_W*x; q=.5*ro*1000*math.sqrt(a*a+b*b+w*w)*ib
    return u,v,w,(m-c)*x-q*a+ax,(m-c)*y-q*b+ay,(m-k*(3-5*z2))*z-q*w+az
def rk(y,a,b,beta,ts=None,d=(0,0,0),hmax=20.,out=None):
    s=tuple(map(float,y)); ib=1/beta; got=[]; t=a; sg=1 if b>a else -1
    for e in (list(ts) if ts is not None else [])+[b]:
        n=max(1,math.ceil(abs(e-t)/hmax-1e-9)) if e!=t else 0; h=(e-t)/n if n else 0; t0=t
        for i in range(n):
            if out is not None: out.append((t0+i*h,np.array(s)))
            k1=_f(*s,ib,*d); k2=_f(*[p+q*h/2 for p,q in zip(s,k1)],ib,*d); k3=_f(*[p+q*h/2 for p,q in zip(s,k2)],ib,*d); k4=_f(*[p+q*h for p,q in zip(s,k3)],ib,*d)
            s=tuple(p+(A+2*B+2*C+E)*h/6 for p,A,B,C,E in zip(s,k1,k2,k3,k4))
        t=e; got.append(np.array(s))
    return got[-1] if ts is None else got

# ---- 打ち上げ ----
PAD=(28.60839,-80.60433); G0=9.80665
# 重さ kg・推力 N（公表の重さと、真空の推力 2091 kN x 3・比推力 453.5/363 秒。固体は総推力から）
M0,MSRBP,MSRBJ,MORB,MET,MP=2018470.,1010140.,164524.,97933.,35885.,709787.
_ts=np.array([0,1,20,40,52,62,80,100,110,118,124,132]); _ps=np.array([1.10,1.14,1.20,1.02,.93,.92,1.05,.88,.78,.35,.06,0])
_I=np.concatenate([[0],np.cumsum((_ps[1:]+_ps[:-1])/2*np.diff(_ts))]); FB=MSRBP*267*G0/_I[-1]
def srb(t): 
    if t>=132: return 0,1
    k=np.searchsorted(_ts,t,side='right')-1; p=np.interp(t,_ts,_ps); return p,(_I[k]+(_ps[k]+p)/2*(t-_ts[k]))/_I[-1]
def thr(t,m,k): 
    a=.65 if 30<t<58 else 1.0
    f=a*k*2091e3*3; lim=3*G0*m
    return min(f,lim)
KN=np.array([8,20,40,60,90,132,133,180,240,310,400,514.])
def asc(x,h=2.,out=None):
    az,ks,yaw=x[0],x[1],x[2]; pit=np.concatenate([[90],x[3:]]); 
    p0=V.ll2i(*PAD,T0); y=np.concatenate([p0,V.W*np.array([-p0[1],p0[0],0])]); up0=p0/np.linalg.norm(p0); e=np.cross([0,0,1.],up0); e/=np.linalg.norm(e); n=np.cross(up0,e); N=np.cross(up0,e*math.sin(az*D)+n*math.cos(az*D))
    mp=MP; t=0.; rec={}
    def dirn(t,r):
        R=math.sqrt(r@r); up=r/R; H=np.cross(N,up); H/=math.sqrt(H@H); a=np.interp(t,KN,pit)*D; b=yaw*D if t>132 else 0; c=np.cross(H,up); return (up*math.sin(a)+math.cos(a)*(H*math.cos(b)+c*math.sin(b)))
    def f(t,y,m,Fm,Fb,al):
        r=y[:3]; v=y[3:]; d=dirn(t,r); R=math.sqrt(r@r); k=_k/R**5; z2=(r[2]/R)**2; g=-MU*r/R**3-k*r*np.array([1-5*z2,1-5*z2,3-5*z2]); vr=v-V.W*np.array([-r[1],r[0],0]); s=math.sqrt(vr@vr)
        q=.5*V.rho(max(al,0))*s*1e3*(72 if t<132 else 60)/m if al<120 else 0
        return np.concatenate([v,g+(Fm+Fb)/m/1000*d-q*vr])
    while t<TM-1e-9:
        st=min(h,min([b for b in (8,20,30,58,132,133,340,TM) if b>t+1e-9])-t); al=V.geo(y[:3],T0+t)[2]; p=math.exp(-max(al,0)/7.2)
        ps,us=srb(t+st/2); m=MORB+MET+mp+(MSRBJ+MSRBP*(1-us) if t<132 else 0); Fv=thr(t,m,ks); mp-=Fv/(453.5*G0)*st; Fm=Fv*(1-p*(1-363/453.5)); Fb=ps*FB*(1-p*.115) if t<132 else 0
        if out is not None: out.append((t,y.copy(),dirn(t+1e-6,y[:3]),m,(Fm+Fb)/m/G0,al))
        k1=f(t+1e-6,y,m,Fm,Fb,al);k2=f(t+st/2,y+k1*st/2,m,Fm,Fb,al);k3=f(t+st/2,y+k2*st/2,m,Fm,Fb,al);k4=f(t+st-1e-6,y+k3*st,m,Fm,Fb,al); y=y+(k1+2*k2+2*k3+k4)*st/6; t+=st
        if abs(t-132)<1e-6 or abs(t-340)<1e-6: rec[round(t)]=y.copy()
    if out is not None: out.append((t,y.copy(),dirn(t,y[:3]),MORB+MET+mp,0,V.geo(y[:3],T0+t)[2]))
    return y,rec,mp

# ---- 軌道 ----
def lvlh(y): v=y[3:]/np.linalg.norm(y[3:]); u=y[:3]/np.linalg.norm(y[:3]); u=u-v*(u@v); u/=np.linalg.norm(u); return v,u,np.cross(v,u)
def burn(y,a,b,dv,beta=400,ts=None):
    v0=lvlh(y); d=(v0[0]*dv[0]+v0[1]*dv[1]+v0[2]*dv[2])/(b-a)
    return rk(y,a,b,beta,ts,tuple(d))
def run(y0,out):
    y=y0; t=T0+TM; beta=ORB["beta"]
    for k,(a,b) in enumerate(OMS_T):
        g=rk(y,t,T0+a,beta,None,out=out); v0=lvlh(g); d=np.array(OMS[3*k:3*k+3])*1e-3/(b-a); d=v0[0]*d[0]+v0[1]*d[1]+v0[2]*d[2]
        y=rk(g,T0+a,T0+b,beta,None,tuple(d),hmax=5.,out=out); t=T0+b
    return y


def build():
    """(軌跡の点 [秒, 位置, 速度]、姿勢の表の行)"""
    ap=[]; asc(np.array(ASC),2.,ap); out=[(T0+q[0],q[1]) for q in ap]
    o=[]; y=run(ap[-1][1],o); out+=o[1:]
    orb=ORB; beta=ORB['beta']; o=[]; yb=rk(np.array(orb['y4']),T0+25571,T0+53*3600+28*60,beta,out=o); out+=o
    tb=T0+53*3600+28*60; te=tb+160; v0=lvlh(yb); dv=np.array(orb['dv'])*1e-3/160; dd=v0[0]*dv[0]+v0[1]*dv[1]+v0[2]*dv[2]; o=[]; rk(yb,tb,te,beta,None,tuple(dd),hmax=5.,out=o); out+=o
    o=[]; Xe=rk(inert(P0[0]),TT(P0[0]),te,500,out=o); out+=[(te,Xe)]+o[:0:-1]
    print('burn end gap m',np.linalg.norm(rk(yb,tb,te,beta,None,tuple(dd),hmax=5.)[:3]-Xe[:3])*1000)
    gap=np.array(orb['y4'])-y; print('OMS-4 join gap m',np.linalg.norm(gap[:3])*1000,'m/s',np.linalg.norm(gap[3:])*1000)
    P=[[t,V.fix(q[:3],t),V.fv(q[:3],q[3:],t)] for t,q in out]
    for r in P0: p,v=ecef(r); P.append([TT(r),p,v])
    # 着陸: 数表の高さは止まった後も 5 m ほど動くので、湖底の面（671.3 − 5.55 m）から車輪の高さで決め直す
    def pit(r): return r[8] if r[0]<2310 else -3.8*(lambda u:u*u*(3-2*u))(min(1,(r[0]-2305)/6))
    def h2v(r,H): L=V.geo(r,0); u=V.up_(r); return r+u*(H-L[2])
    P_=[q for q in P if q[0]>=TT([2280])-1e-6]; P=[q for q in P if q[0]<TT([2285])-1e-6]; tq=[q[0] for q in P_]; pq_=[pit(r)*D for r in P0 if r[0]>=2280]
    LG=V.geo(P_[-1][1],0)[2]*1000   # 止まった時の高さ
    def lp(t):
        if t>=tq[-1]: a=P_[-1]; k=min(3.,t-tq[-1]); r=a[1]+a[2]*(k-k*k/6)
        else:
            i=max(0,int(np.searchsorted(tq,t,'right'))-1); a,b=P_[i],P_[i+1]; h=b[0]-a[0]; u=(t-a[0])/h
            r=(2*u**3-3*u*u+1)*a[1]+(u**3-2*u*u+u)*h*a[2]+(3*u*u-2*u**3)*b[1]+(u**3-u*u)*h*b[2]
        th=np.interp(t,tq,pq_); x=t-TT([0]); h=V.geo(r,0)[2]*1000; k=min(1,max(0,(x-2291)/10)); k=1-k*k*(3-2*k)
        b=min(1,max(0,(x-2280)/8)); b=b*b*(3-2*b)
        return h2v(r,(h*(1-b)+b*(LG-5.55+5.70*math.cos(th)+2.03*math.sin(th)+(h-LG)*k))/1000)
    for t in np.arange(TT([2285]),tq[-1]+3.01,1.): P.append([t,lp(t),(lp(t+.05)-lp(t-.05))/.1])
    P[-1][2]=np.zeros(3)
    # 離昇: 台の上の高さ（原点は噴射口の下端から 17.4 m）を足し、130 秒で記録の道へ戻す
    for q in P:
        s=q[0]-T0
        if s<130: w=1-s/130; q[1]=q[1]+V.up_(q[1])*.01756*w*w*(3-2*w); q[2]=q[2]-V.up_(q[1])*.01756*6*w*(1-w)/130
    P[0][2]=np.zeros(3)
    end=P[-1]; P.append([end[0]+1800,end[1],np.zeros(3)])
    for a,b in zip(P,P[1:]):
        assert b[0]>a[0],(a[0],b[0])
    def thin(A,tol=.002):
        A=np.array([[a[0],*a[1],*a[2]] for a in A]); keep=[0]; i=0; n=len(A)
        def ok(i,j):
            if j-i<2: return True
            a,b=A[i],A[j]; h=b[0]-a[0]; x=A[i+1:j]; u=((x[:,0]-a[0])/h)[:,None]
            p=(2*u**3-3*u*u+1)*a[1:4]+(u**3-2*u*u+u)*h*a[4:7]+(3*u*u-2*u**3)*b[1:4]+(u**3-u*u)*h*b[4:7]; return np.abs(p-x[:,1:4]).max()<tol
        while i<n-1:
            j=i+1
            while j+1<n and A[j+1,0]-A[i,0]<=(3 if A[i,0]-T0<130 else 90) and ok(i,j+1) and not A[j,0]>=TT(P0[0]): j+=1
            keep.append(j); i=j
        return A[keep]
    m=thin(P); m=np.vstack([[m[0,0]-120,*m[0,1:4],0,0,0],m]); print(len(P),'->',len(m),'points')
    # ---- 姿勢 ---- 機体の軸 x=機首 y=右 z=下 を、地面の北・東・下（N）か、進む向き・右・下（L: 慣性の速度の水平の向き）で
    def ned(r,t): f=V.fix(r,t); u=V.up_(f); lo=math.atan2(f[1],f[0]); e=np.array([-math.sin(lo),math.cos(lo),0]); n=np.cross(u,e); return np.array([rot(n,t),rot(e,t),rot(-u,t)])
    def lv(y,t): N=ned(y[:3],t); h=y[3:]-N[2]*(N[2]@y[3:]); h/=np.linalg.norm(h); return np.array([h,np.cross(N[2],h),N[2]])
    def quat(M):   # 行: 機体の軸（基準の系の成分）
        m=M.T; w=math.sqrt(max(0,1+m[0,0]+m[1,1]+m[2,2]))/2
        if w>.05: q=[w,(m[2,1]-m[1,2])/4/w,(m[0,2]-m[2,0])/4/w,(m[1,0]-m[0,1])/4/w]
        else:
            K=np.array([[m[0,0]-m[1,1]-m[2,2],0,0,0],[m[0,1]+m[1,0],m[1,1]-m[0,0]-m[2,2],0,0],[m[0,2]+m[2,0],m[1,2]+m[2,1],m[2,2]-m[0,0]-m[1,1],0],[m[2,1]-m[1,2],m[0,2]-m[2,0],m[1,0]-m[0,1],m[0,0]+m[1,1]+m[2,2]]])/3
            e,vv=np.linalg.eigh(K); z=vv[:,-1]; q=[z[3],z[0],z[1],z[2]]
        return np.array(q)
    def ypr(y,p,r):
        y,p,r=y*D,p*D,r*D; cy,sy,cp,sp,cr,sr=math.cos(y),math.sin(y),math.cos(p),math.sin(p),math.cos(r),math.sin(r)
        return np.array([[cp*cy,cp*sy,-sp],[sr*sp*cy-cr*sy,sr*sp*sy+cr*cy,sr*cp],[cr*sp*cy+sr*sy,cr*sp*sy-sr*cy,cr*cp]])
    def frame(nose,dorsal): x=nose/np.linalg.norm(nose); z=-dorsal; z=z-x*(z@x); z/=np.linalg.norm(z); return np.array([x,np.cross(z,x),z])
    A=[]   # (秒, 系 0=N 1=L, 四元数)
    sm=lambda x:(lambda u:u*u*(3-2*u))(min(1,max(0,x)))
    AP=[]
    for a,b in zip(ap,ap[1:]):   # 回る間（8〜21 秒）は 0.4 秒ごとに
        n=5 if a[0]<62 else 1; AP+=[(a[0]+(b[0]-a[0])*k/n,a[1]+(b[1]-a[1])*k/n,a[2]+(b[2]-a[2])*k/n) for k in range(n)]
    for q in AP+[ap[-1]]:
        t,y,d=q[0],q[1],q[2]; F=ned(y[:3],T0+t); dn=F@d
        az=180+(61.3-180)*sm((t-8)/13); hd=np.array([math.cos(az*D),math.sin(az*D),0]); w=sm((t-21)/40); A.append((t,0,quat(frame(dn,hd*(1-w)+np.array([0,0,1e-3+w])))))
    f514=lv(ap[-1][1],T0+TM)@(ap[-1][2]); M=frame(f514,np.array([0,0,1.])); A.append((TM+.01,1,quat(M)))
    seg=lambda t,m: A.append((t,1,quat(m)))
    seg(545,M)
    H180=ypr(0,0,180); X=np.array(OMS).reshape(4,3)
    def bd(v,roll=180):   # 噴射の向き（進む向き・上・横）→ 機首
        n=np.array([v[0],v[2],-v[1]]); return frame(n,np.array([0,0,1.]))
    for (a,b,_),v,pre in zip([(*q,0) for q in OMS_T],X,(60,300,300,300)):
        seg(a-20,bd(v)); seg(b+10,bd(v)); 
        if a>700: A.insert(len(A)-2,(a-pre,1,quat(H180)))
        seg(b+pre,H180)
    MT=tb-T0; dvv=np.array(orb['dv']); seg(MT-1500,H180); seg(MT-1200,ypr(-90,0,180)); seg(MT-900,ypr(-179.99,0,180)); seg(MT-30,bd(dvv)); seg(MT+170,bd(dvv)); seg(MT+260,ypr(-179.99,0,180))
    r0=P0[0]; tt=TT(r0); y=inert(r0); E=ypr(*r0[7:10])@ned(y[:3],tt)@lv(y,tt).T; et=tt-T0
    seg(MT+320,ypr(-180,-60,180)); seg(MT+400,ypr(0,85,0)); seg(MT+470,E); seg(et-.01,E)
    for r in P0:
        p=r[8]; 
        if r[0]>=2310: p=-3.8*sm((r[0]-2305)/6)   # 前輪が付いた後（数表の縦揺れは着地の後 4 度の幅で揺れるので、止まった時の値に）
        A.append((TT(r)-T0,0,quat(ypr(r[7],p,r[9] if r[0]<2300 else 0))))
    A.sort(key=lambda a:a[0]); L=[]; pq=None
    for t,f,q in A:
        if pq is not None and q@pq<0: q=-q
        pq=q; L.append('{%.2f, %d, %.5f, %.5f, %.5f, %.5f}'%(t,f,*q))
    rows='\n'.join('    '+', '.join(L[i:i+3])+',' for i in range(0,len(L),3))
    return m,L


def _build():
    keep,V.JD0=V.JD0,JD0   # 恒星時の基準日を替えて計算し、終わったら戻す
    try: return build()
    finally: V.JD0=keep


def track_blob(m):
    day0=(datetime.datetime(1981,4,12)-datetime.datetime(2000,1,1,12)).total_seconds()/86400
    b=struct.pack("<32sI",NAME.encode(),1)+struct.pack("<i6dI",3|0x20000,*([0]*6),len(m))
    for r in m: b+=struct.pack("<4d3f",day0+(r[0]+DT)/86400,*r[1:])
    return b


def blob():
    """probes.bin（圧縮前）に入れる 1 本"""
    return track_blob(_build()[0])


def write_attitude(L):
    rows="\n".join("    "+", ".join(L[i:i+3])+"," for i in range(0,len(L),3))
    with open(os.path.join(HERE,"..","src","sts1_attitude.h"),"w") as f:
        f.write('''// Solar System Voyager — Copyright (c) 2026 hubstacksea
// MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
#pragma once
// スペースシャトル初飛行（STS-1）の機体の向き。tools/sts1_path.py が書き出す。打ち上げからの秒、系（0: 北・東・下、1: 進む向き・右・下）、
// 四元数 w x y z（機首・右翼・腹の軸）。突入から着陸までは NASA CR-3561 の数表、上昇は計算した推力の向き、軌道の上は推定
struct Sts1Att { double s; int f; float w, x, y, z; };
static const Sts1Att STS1_ATT[] = {
'''+rows+'\n};\nstatic const int STS1_ATT_N = (int)(sizeof STS1_ATT / sizeof STS1_ATT[0]);\n')


def main():
    m,L=_build(); write_attitude(L)
    path=os.path.join(HERE,"..","assets","probes.bin")
    raw=probes_codec.decode(open(path,"rb").read()); n=struct.unpack_from("<I",raw,0)[0]
    at,parts=4,[]
    for _ in range(n):
        a=at; nm,ns=struct.unpack_from("<32sI",raw,at); at+=36
        for _ in range(ns):
            q=struct.unpack_from("<i",raw,at)[0]; hl=56+(8 if q&0x10000 else 0); at+=hl+44*struct.unpack_from("<I",raw,at+hl-4)[0]
        parts.append((nm.split(b"\0")[0].decode(),raw[a:at]))
    parts=[p for p in parts if p[0]!=NAME]; k=[p[0] for p in parts].index("Vostok 1 Capsule")+1   # src/solar_data.h の PROBES の順
    enc=probes_codec.encode(struct.pack("<I",len(parts)+1)+b"".join(p[1] for p in parts[:k])+track_blob(m)+b"".join(p[1] for p in parts[k:]))
    with open(path,"wb") as f: f.write(enc)
    side=os.path.join(HERE,"probe_blends.json"); j=json.load(open(side)); j["probes_sha256"]=hashlib.sha256(enc).hexdigest()
    with open(side,"w") as f: json.dump(j,f,indent=0)
    print("wrote",len(enc),"bytes")


if __name__=="__main__":
    main()
