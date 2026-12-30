#!/usr/bin/env python3
"""ガガーリンのボストーク 1 号（1961-04-12）の道を、公表されている値から計算する。

宇宙船の軌道のデータは公開されていないので、次の値に合う飛行を数値積分で組み立てる:
  打ち上げ 06:06:59.7 UT、第 1 段の分離 119 秒、フェアリング 152 秒（150〜154 秒）、第 2 段の分離 299 秒、第 3 段の停止 676 秒、
  軌道 181 x 327 km・傾き 64.95°、逆噴射 07:25:48.2 から約 40 秒で 132 m/s、高度 7 km で脱出、カプセルの着地点 51.270682N 45.99727E、
  ガガーリンの着地 07:53（カプセルから約 1.5 km）
  （russianspaceweb.com の vostok1_orbit・vostok1_landing・vostok_lv、ESA "The flight of Vostok 1"、Wikipedia "Vostok 1"）
推定: 上昇中の機首の上げ方（いちばんなめらかなもの）、逆噴射の向き（着地点に合わせて解く）、大気の中の抵抗、パラシュートの開き方、
ガガーリンが離れた方向。道は 2 本とも地球固定の 1 区間で、make_probe_assets.py が MMX の後に加える。
単独で実行すると、今の assets/probes.bin の 2 本だけを計算し直して入れ替える（ほかの軌跡は 1 ビットも変えない）。
"""
import datetime
import hashlib
import json
import math
import os
import struct
import sys

import numpy as np
from scipy.integrate import solve_ivp
from scipy.optimize import least_squares

import probes_codec

HERE = os.path.dirname(os.path.abspath(__file__))
NAMES = ("Vostok 1", "Vostok 1 Capsule")

MU,RE,J2,F=398600.4418,6378.137,1.08263e-3,0.0033528; D=math.pi/180; W=7.292115e-5
# 秒の原点: 1961-04-12 00:00 UT
JD0=2437401.5; T=lambda h,m,s:h*3600+m*60+s
def gmst(t): return (280.46061837+360.98564736629*(JD0+t/86400-2451545.0))*D
def ll2i(la,lo,t):
    a=gmst(t)+lo*D; la=math.atan((1-F)**2*math.tan(la*D)); r=RE*(1-F*math.sin(la)**2); return r*np.array([math.cos(la)*math.cos(a),math.cos(la)*math.sin(a),math.sin(la)])
def geo(r,t):
    R=np.linalg.norm(r); gc=math.asin(r[2]/R); la=math.atan(math.tan(gc)/(1-F)**2)/D; lo=((math.atan2(r[1],r[0])-gmst(t))/D+180)%360-180
    return la,lo,R-RE*(1-F*math.sin(gc)**2)
def sun(t):
    n=JD0+t/86400-2451545.0; g=(357.528+.9856003*n)*D; L=(280.460+.9856474*n+1.915*math.sin(g)+.02*math.sin(2*g))*D; e=23.44*D
    return np.array([math.cos(L),math.cos(e)*math.sin(L),math.sin(e)*math.sin(L)])
# 大気の密度（米国標準大気の表を対数で補間）kg/m3
H=[0,5,10,15,20,30,40,50,60,70,80,90,100,110,120,130,150,180,200,250,300,400]
RHO=[1.225,.7364,.4135,.1948,.08891,.01841,3.996e-3,1.027e-3,3.097e-4,8.283e-5,1.846e-5,3.416e-6,5.604e-7,9.708e-8,2.222e-8,8.152e-9,2.076e-9,5.194e-10,2.541e-10,6.073e-11,1.916e-11,2.803e-12]
rho=lambda h: math.exp(np.interp(h,H,np.log(RHO)))
def acc(t,y,beta):
    r,v=y[:3],y[3:]; R=np.linalg.norm(r); z2=(r[2]/R)**2; k=1.5*J2*MU*RE**2/R**5
    a=-MU*r/R**3-k*r*np.array([1-5*z2,1-5*z2,3-5*z2]); h=geo(r,t)[2]
    vr=v-W*np.array([-r[1],r[0],0]); s=np.linalg.norm(vr)
    return np.concatenate([v,a-.5*rho(max(h,0))*1000*s*vr/beta])
PAD=(45.920278,63.342222); T0=T(6,6,59.7); TC=T0+676; TB=T(7,25,48.2); LAND=(51.270682,45.99727)
hms = lambda t: '%02d:%02d:%02d' % (t // 3600, t // 60 % 60, t % 60)

# ---- 上昇: 各段の推力と重さから飛行を計算し、投入の状態に合う機首の上げ方を解く ----
G0=9.80665e-3
# 真空の推力 kN・比推力 s・地上の比推力。Block B-D 4 本、A、E
B=(970.86*4,313.,256.); A=(941.,315.,248.); C=(54.5,323.5,323.5)
TB1,TF,TA,TE=119.,152.,299.,676.
MB_DRY,MA_DRY,MF,ME_DRY,MP=4*3.95,7.76,.8,1.34,4.725   # t（第 1・2 段の空の重さの合計 23.56 t）
fl=lambda e:e[0]/(e[1]*G0)/1000   # t/s
ME=fl(C)*(TE-TA)
MA=fl(A)*TA; MB=fl(B)*TB1
M0=MB_DRY+MA_DRY+MF+ME_DRY+MP+ME+MA+MB
RES=RES0=287-M0   # 離昇 287 t との差は、残って捨てる燃料として下の段に
def mass(t):
    m=ME_DRY+MP+ME-fl(C)*max(0,t-TA)
    if t<TF: m+=MF
    if t<TA: m+=MA_DRY+MA-fl(A)*t+RES*.35
    if t<TB1: m+=MB_DRY+MB-fl(B)*t+RES*.65
    return m
def thrust(t,h):
    p=math.exp(-max(h,0)/7.2) if h<90 else 0
    k=lambda e:e[0]*(1-p*(1-e[2]/e[1]))
    return (k(B) if t<TB1 else 0)+(k(A) if t<TA else k(C))
AREA=lambda t: 30. if t<TB1 else 7. 
KN=np.array([0,12,35,70,119,200,299,300,420,550,676.])
def fly(z,step=1.0,out=None):
    global RES
    RES=RES0*z[0]; x=z[1:]
    az=x[0]*D; pit=np.concatenate([[90,90],x[1:]])
    p0=ll2i(*PAD,T0); w=W*np.array([-p0[1],p0[0],0]); y=np.concatenate([p0,w,]); t=0.
    up0=p0/np.linalg.norm(p0); e=np.cross([0,0,1.],up0); e/=np.linalg.norm(e); n=np.cross(up0,e)
    # 操縦の面: 発射台の真上と方位を含む、慣性空間に固定の面
    hdir=e*math.sin(az)+n*math.cos(az); N=np.cross(up0,hdir)
    def f(t,y):
        r,v=y[:3],y[3:]; R=np.linalg.norm(r); up=r/R; h=np.cross(N,up); h/=np.linalg.norm(h); a=np.interp(t,KN,pit)*D
        d=up*math.sin(a)+h*math.cos(a); al=geo(r,T0+t)[2]; F=thrust(t,al)/mass(t)/1000
        z2=(r[2]/R)**2; k=1.5*J2*MU*RE**2/R**5; g=-MU*r/R**3-k*r*np.array([1-5*z2,1-5*z2,3-5*z2])
        vr=v-W*np.array([-r[1],r[0],0]); s=np.linalg.norm(vr); q=.5*rho(max(al,0))*s*s*1e6*.4*AREA(t)/(mass(t)*1000)/1000 if s>0 and al<120 else 0
        return np.concatenate([v,g+F*d-(q*vr/s if s>0 else 0)])
    while t<TE-1e-9:
        nb=min([b for b in (12,35,70,TB1,TF,200,TA,300,420,550,TE) if b>t+1e-9]+[TE]); h=min(step,nb-t)
        if out is not None: out.append((t,y.copy(),mass(t)))
        k1=f(t+1e-6,y);k2=f(t+h/2,y+k1*h/2);k3=f(t+h/2,y+k2*h/2);k4=f(t+h-1e-6,y+k3*h); y=y+(k1+2*k2+2*k3+k4)*h/6; t+=h
    if out is not None: out.append((t,y.copy(),mass(TE)))
    return y
def elem(y):
    r,v=y[:3],y[3:]; R=np.linalg.norm(r); V=np.linalg.norm(v); H=np.cross(r,v); inc=math.acos(H[2]/np.linalg.norm(H))/D
    a=1/(2/R-V*V/MU); ev=np.cross(v,H)/MU-r/R; e=np.linalg.norm(ev); return R,V,math.asin(r@v/R/V)/D,inc,a,e

def ascent():
    """第 3 段の停止までの (打ち上げからの秒, 慣性系の状態)"""
    def miss(z):
        y=fly(z,6.0); R,V,g,i,a,e=elem(y); h=geo(y[:3],T0+676)[2]
        p=np.diff(z[2:7])/np.diff(KN[2:7]); s=np.diff(z[8:])/np.diff(KN[8:])
        return np.concatenate([[(h-184)/1,(V-7.8415)/.001,(g-.1)/.02,(i-64.95)/.01],np.diff(p)*1.0,np.diff(s)*1.0,[(z[7]-z[8])/40,(z[0]-.5)/2]])
    z0=[.0,34.6,69.5,41.3,24,21,17,17,14,8,3.]
    q=least_squares(miss,z0,diff_step=2e-3,max_nfev=22,x_scale=[.2,.5,5,5,5,5,5,5,5,5,5],bounds=([-1.0,30]+[-20]*9,[1,40]+[90]*9)); z=q.x
    o=[]; fly(z,1.0,o); R,V,g,i,_,_=elem(o[-1][1])
    print("ascent: cost %.2f h %.1f km v %.4f km/s gamma %.3f inc %.2f" % (q.cost, geo(o[-1][1][:3],T0+676)[2], V, g, i))
    return [(k[0],k[1]) for k in o]

# ---- 軌道・逆噴射・突入・パラシュート ----
def descend(y0,x,rt=1e-8):
    k=dict(rtol=rt,atol=rt*10,dense_output=True); pit=x[0]*D; yaw=x[1]*D; dv=.132
    def ba(t,y):
        d=acc(t,y,1100); r,v=y[:3],y[3:]; vh=v/np.linalg.norm(v); u=r/np.linalg.norm(r); u=u-vh*(u@vh); u/=np.linalg.norm(u); n=np.cross(vh,u); d[3:]+=dv/40*(-vh*math.cos(pit)*math.cos(yaw)-u*math.sin(pit)+n*math.cos(pit)*math.sin(yaw)); return d
    s1=solve_ivp(acc,(TC,TB),y0,args=(1100,),**k); s2=solve_ivp(ba,(TB,TB+40),s1.y[:,-1],**k); s3=solve_ivp(acc,(TB+40,T(7,36,0)),s2.y[:,-1],args=(1100,),**k)
    ev=lambda t,y,b: geo(y[:3],t)[2]-7; ev.terminal=True
    return s1,s2,s3,solve_ivp(acc,(T(7,36,0),T(8,0,0)),s3.y[:,-1],args=(620,),events=ev,**k)

def flight():
    """慣性系の道 [t, r, v] と、脱出・減速用・主のパラシュート・カプセルの着地の時刻、逆噴射の向き"""
    up=ascent(); y0=up[-1][1]
    x=np.array([15.93,-31.54])   # 逆噴射の下向き・横（度）の初めの値
    def miss(x):
        s=descend(y0,x,1e-9)[3]; g=geo(s.y[:3,-1],s.t[-1]); return np.array([g[0]-LAND[0]+.0015,g[1]-LAND[1]+.0015])
    for _ in range(6):
        m=miss(x)
        if np.abs(m).max()<4e-4: break
        J=np.array([(miss(x+d)-m)/.5 for d in np.eye(2)*.5]).T; x=x-np.linalg.solve(J,m)
    S_=descend(y0,x)
    y=S_[0].y[:,-1]; vh=y[3:]/np.linalg.norm(y[3:]); u=y[:3]/np.linalg.norm(y[:3]); u=u-vh*(u@vh); u/=np.linalg.norm(u); n=np.cross(vh,u); p,w=x*D
    th=-vh*math.cos(p)*math.cos(w)-u*math.sin(p)+n*math.cos(p)*math.sin(w)
    print("retrofire: pitch %.2f yaw %.2f, %.1f deg from anti-Sun" % (x[0],x[1],math.degrees(math.acos(-th@sun(TB)))))
    # パラシュート: 高度 7 km から先。4 km で減速用、2.5 km で主（秒速 10 m。開き方は推定）
    yy=S_[3].y[:,-1]; t=S_[3].t[-1]; tail=[(t,yy.copy())]; bt=620.; t4=t25=None
    while geo(yy[:3],t)[2]>0 and t<T(8,0,0):
        h=geo(yy[:3],t)[2]
        if h<4 and t4 is None: t4=t
        if h<2.5 and t25 is None: t25=t
        w1=min(1,(t-t4)/3) if t4 else 0; w2=min(1,(t-t25)/6) if t25 else 0
        ib=1/620.+w1*(1/62.)+w2*(1/6.2)*w2; st=.1
        f=lambda tt,q:acc(tt,q,1/ib); k1=f(t,yy);k2=f(t+st/2,yy+k1*st/2);k3=f(t+st/2,yy+k2*st/2);k4=f(t+st,yy+k3*st); yy=yy+(k1+2*k2+2*k3+k4)*st/6; t+=st
        tail.append((t,yy.copy()))
    g=geo(yy[:3],t); vr=yy[3:]-W*np.array([-yy[1],yy[0],0]); print('減速用 %s 主 %s 着地 %s %.4fN %.4fE 秒速 %.1f m'%(hms(t4),hms(t25),hms(t),g[0],g[1],np.linalg.norm(vr)*1000))
    out=[(T0+a,b) for a,b in up[:-1]]
    for s,st in ((S_[0],10.),(S_[1],2.),(S_[2],5.),(S_[3],1.)):
        a=s.t[0]; e=s.t[-1]
        while a<e-1e-6: out.append((a,s.sol(a))); a+=st
    out+=tail[::10]; out.append(tail[-1]); q=np.array([np.concatenate([[a],b]) for a,b in out])
    return q, (S_[3].t[-1],t4,t25,t), th

# ---- 地球固定の点 ----
def fix(r,t):
    g=gmst(t); c,s=math.cos(g),math.sin(g); return np.array([c*r[0]+s*r[1],-s*r[0]+c*r[1],r[2]])
def fv(r,v,t): return fix(v-W*np.array([-r[1],r[0],0]),t)
def up_(f):
    la=math.atan2(f[2],math.hypot(f[0],f[1])); la=math.atan(math.tan(la)/0.99330562); lo=math.atan2(f[1],f[0]); return np.array([math.cos(la)*math.cos(lo),math.cos(la)*math.sin(lo),math.sin(la)])

def tracks():
    """[(名前, [(UT の秒, 位置, 速度)])]"""
    q,(tE,t4,t25,tL),th=flight()
    q=q[np.concatenate([[True],np.diff(q[:,0])>1e-3])]
    P=[]
    for r in q:
        t=r[0]; f=fix(r[1:4],t); v=fv(r[1:4],r[4:7],t); s=t-T0
        lift=.0346*(1-min(1,max(0,s)/119)**2*(3-2*min(1,max(0,s)/119))) if s<119 else 0
        if t>tL-20: lift+=.00115*min(1,(t-tL+20)/20)
        P.append([t,f+up_(f)*lift,v])
    for i in range(1,len(P)-1):   # 速度は位置と合わせ直す所（持ち上げた所）だけ
        if P[i][0]-T0<120 or P[i][0]>tL-21: P[i][2]=((P[i+1][1]-P[i][1])/(P[i+1][0]-P[i][0])+(P[i][1]-P[i-1][1])/(P[i][0]-P[i-1][0]))/2
    P[0][2]=np.zeros(3); P[-1][2]=np.zeros(3)
    def lerp(A,t):
        k=max(1,min(len(A)-1,next(i for i,a in enumerate(A) if a[0]>=t))); a,b=A[k-1],A[k]; h=b[0]-a[0]; u=(t-a[0])/h
        p=(2*u**3-3*u*u+1)*a[1]+(u**3-2*u*u+u)*h*a[2]+(3*u*u-2*u**3)*b[1]+(u**3-u*u)*h*b[2]
        d=((6*u*u-6*u)*a[1]+(6*u-6*u*u)*b[1])/h+(3*u*u-4*u+1)*a[2]+(3*u*u-2*u)*b[2]; return p,d
    E_=T(7,53,0); gp,gv=lerp(P,tE); L=P[-1][1]
    # ガガーリン: 高度 7 km で脱出し、座席の減速用パラシュート、4 km から自分のパラシュート。10:53 に、カプセルの 1.5 km 東北東に着地（向きは推定）
    u=up_(L); east=np.array([-math.sin(math.atan2(L[1],L[0])),math.cos(math.atan2(L[1],L[0])),0]); north=np.cross(u,east); 
    def height(f):
        a,b=6378.137,6356.7523; return np.linalg.norm(f)-1/math.sqrt((1-(f[2]/np.linalg.norm(f))**2)/a**2+(f[2]/np.linalg.norm(f))**2/b**2)
    h0=height(gp); rh=lambda h: math.exp(-h/8.5)
    def fall(v0):   # 主パラシュートの海面での落ちる速さ v0 (km/s)
        h,vz,t,o=h0,-gv@u,tE,[]
        vz=(-(gv@u)); 
        while h>0.0009 and t<E_+900:
            o.append((t,h)); w=min(1,max(0,(4.0-h)/.12)); term=(.055*(1-w)+v0*w)/math.sqrt(rh(h)); vz+=(term-vz)*min(1,.1/ (1.2)); h-=vz*.1; t+=.1
        o.append((t,.0009)); return o
    a,b=.003,.02
    for _ in range(40):
        m=(a+b)/2
        if fall(m)[-1][0]>E_: a=m
        else: b=m
    o=fall(m); print('ガガーリンの主パラシュート 海面で秒速 %.2f m 着地 %s'%(m*1000,hms(o[-1][0])))
    tgt=L+north*.6+east*1.375; G=[]; hz0=gv-u*(gv@u); base=gp-up_(gp)*h0
    for t,h in o[::10]+[o[-1]]:
        s=(t-tE)/(o[-1][0]-tE); w=s*s*(3-2*s); x=t-tE; drift=hz0*4*(1-math.exp(-x/4))*(1-w)
        f=base*(1-w)+tgt*w+drift; f=f-up_(f)*height(f); G.append([t,f+up_(f)*h,None])
    G=[g for i,g in enumerate(G) if i==0 or g[0]-G[i-1][0]>.05]; G[0][1]=gp
    for i in range(1,len(G)-1): G[i][2]=((G[i+1][1]-G[i][1])/(G[i+1][0]-G[i][0])+(G[i][1]-G[i-1][1])/(G[i][0]-G[i-1][0]))/2
    G[0][2]=gv; G[-1][2]=np.zeros(3)
    main=[p for p in P if p[0]<tE-.3]+G; cap=[[tE,gp,gv]]+[p for p in P if p[0]>tE+.3]
    for A,te in ((main,T(8,3,0)),(cap,tL+15)):
        t,p=A[-1][:2]
        while t<te-1e-6: t=min(te,t+5); A.append([t,p,np.zeros(3)])   # 着いた後は止まる
    def thin(A,tol=.002):
        A=np.array([[a[0],*a[1],*a[2]] for a in A]); keep=[0]; i=0; n=len(A)
        def ok(i,j):
            if j-i<2: return True
            a,b=A[i],A[j]; h=b[0]-a[0]; x=A[i+1:j]; u=((x[:,0]-a[0])/h)[:,None]
            p=(2*u**3-3*u*u+1)*a[1:4]+(u**3-2*u*u+u)*h*a[4:7]+(3*u*u-2*u**3)*b[1:4]+(u**3-u*u)*h*b[4:7]; return np.abs(p-x[:,1:4]).max()<tol
        while i<n-1:
            j=i+1
            dt=3 if A[i,0]-T0<130 or A[i,0]>tE-60 else 90
            while j+1<n and A[j+1,0]-A[i,0]<=dt and ok(i,j+1): j+=1
            keep.append(j); i=j
        return A[keep]
    ob=23.4392911*D; print("thrust (ecliptic)",np.round([th[0],th[1]*math.cos(ob)+th[2]*math.sin(ob),-th[1]*math.sin(ob)+th[2]*math.cos(ob)],5))
    print("eject %s drogue %s main %s capsule lands %s" % tuple(hms(x) for x in (tE,t4,t25,tL)))
    m=thin(main); m=np.vstack([[m[0,0]-120,*m[0,1:4],0,0,0],m])   # 発射台で待つ 2 分
    return [(NAMES[0],m),(NAMES[1],thin(cap))]


# 力学時: アプリの ΔT（1961〜1962.25 年の式）
OBS0=float(open(HERE+'/../src/app/bodies.h').read().split('DELTA_T_OBS[] = {')[1].split(',')[0].split('\n')[-1]) if 'DELTA_T_OBS[] = {' in open(HERE+'/../src/app/bodies.h').read() else 34.0
def dT(d):
    y=2000+d/365.25; t=y-1975; em=45.45+1.067*t-t*t/260-t**3/718; w=max(0,y-1961.25); return em*(1-w)+OBS0*w


def blob():
    """probes.bin（圧縮前）に入れる 2 本。時刻は打ち上げが 06:07:00 になるように 0.3 秒ずらす"""
    day0=(datetime.datetime(1961,4,12)-datetime.datetime(2000,1,1,12)).total_seconds()/86400
    out=b""
    for name,d in tracks():
        out+=struct.pack("<32sI",name.encode(),1)+struct.pack("<i6dI",3|0x20000,*([0]*6),len(d))
        for r in d:
            ut=day0+(r[0]+.3)/86400; out+=struct.pack("<4d3f",ut+dT(ut)/86400,*r[1:])
        print(name,len(d),"points")
    return out


def main():
    path=os.path.join(HERE,"..","assets","probes.bin")
    raw=probes_codec.decode(open(path,"rb").read()); n=struct.unpack_from("<I",raw,0)[0]
    at,parts=4,[]
    for _ in range(n):
        a=at; nm,ns=struct.unpack_from("<32sI",raw,at); at+=36
        for _ in range(ns):
            b=struct.unpack_from("<i",raw,at)[0]; hl=56+(8 if b&0x10000 else 0); at+=hl+44*struct.unpack_from("<I",raw,at+hl-4)[0]
        parts.append((nm.split(b"\0")[0].decode(),raw[a:at]))
    parts=[p for p in parts if p[0] not in NAMES]; k=[p[0] for p in parts].index("MMX")+1
    new=struct.pack("<I",len(parts)+2)+b"".join(p[1] for p in parts[:k])+blob()+b"".join(p[1] for p in parts[k:])
    enc=probes_codec.encode(new)
    with open(path,"wb") as f: f.write(enc)
    side=os.path.join(HERE,"probe_blends.json"); j=json.load(open(side)); j["probes_sha256"]=hashlib.sha256(enc).hexdigest()
    with open(side,"w") as f: json.dump(j,f,indent=0)
    print("wrote",len(enc),"bytes")


if __name__ == "__main__":
    main()
