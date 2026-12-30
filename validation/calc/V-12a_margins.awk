# ENG-001 V-12 a: acceptance margins for the I1a prescribed-speed law (contract C2.6 §5).
# Author: validation_engineer, 2026-12-29. Independent of the implementation.
# Integrates dω/dt = (ω_t − ω)/τ, dθ/dt = ω under IN-TAP-HOLD (analog channel, p held per tick),
# ω_t = 94.25 + 600·p, τ = 0.2 s, dt = 1 ms, with Euler, RK2 (Heun) and RK4 at n_sub = 1, 8, 15,
# and compares every tick against the exact per-tick solution.
# Run: awk -f V-12a_margins.awk
function p_at(t){ if(t>=0.5&&t<0.6) return 1.0; if(t>=2.0&&t<4.0) return 0.3; return 0 }
function f(w,wt){return (wt-w)/tau}
function run(scheme,ns,   k,w,th,we,the,wt,h,s,k1,k2,k3,k4,maxw,maxth,a,t,dw,dth,x,y){
 w=94.25;th=0;we=94.25;the=0;maxw=0;maxth=0;h=dt/ns;a=exp(-dt/tau)
 for(k=0;k<10000;k++){t=k*dt; wt=94.25+600*p_at(t+1e-12)
  for(s=0;s<ns;s++){
   if(scheme==1){dw=h*f(w,wt);dth=h*w}
   else if(scheme==2){k1=f(w,wt);k2=f(w+h*k1,wt);dw=h*(k1+k2)/2;dth=h*(w+(w+h*k1))/2}
   else {k1=f(w,wt);k2=f(w+h/2*k1,wt);k3=f(w+h/2*k2,wt);k4=f(w+h*k3,wt);dw=h/6*(k1+2*k2+2*k3+k4);dth=h/6*(w+2*(w+h/2*k1)+2*(w+h/2*k2)+(w+h*k3))}
   th+=dth;w+=dw}
  the=the+wt*dt+(we-wt)*tau*(1-a); we=wt+(we-wt)*a
  x=w-we; if(x<0)x=-x; if(x>maxw)maxw=x; y=th-the; if(y<0)y=-y; if(y>maxth)maxth=y}
 printf "%s n_sub=%2d  max|ω err|=%.3e rad/s  max|θ err|=%.3e rad\n",(scheme==1?"Euler":scheme==2?"RK2  ":"RK4  "),ns,maxw,maxth}
BEGIN{dt=0.001;tau=0.2; for(sc=1;sc<=3;sc++) for(i=1;i<=3;i++){n=(i==1?1:(i==2?8:15)); run(sc,n)}
 print "Thresholds (V-12 a): ω 6.94e-3 rad/s (1e-5·ω_ref, ω_ref = 694.25 rad/s); θ 1.0e-3 rad"}
