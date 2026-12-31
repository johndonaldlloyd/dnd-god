"use strict";
// Walkable paving in the painted plate's 530 x 662 coordinate space.
// A waypoint never spends a turn. Landmark commands go through the normal move API.
const sites={chapel:[148,282],bridge:[300,253],quay:[222,352],ferry:[333,422]};
const siteNames={chapel:"Chapel",bridge:"Bridge",quay:"Quay",ferry:"Ferry house"};
const paving=[[125,285],[194,275],[271,243],[329,266],[316,286],[353,322],[321,374],[318,397],[350,425],[272,462],[241,489],[262,606],[189,606],[197,485],[92,418],[134,354],[109,312]];
const length2d=(a,b)=>Math.hypot(a[0]-b[0],a[1]-b[1]);
const mix=(a,b,t)=>a.map((x,i)=>x+(b[i]-x)*t);
function onRoad([x,y]){
  let inside=false;
  for(let i=0,j=paving.length-1;i<paving.length;j=i++){
    const [a,b]=paving[i],[c,d]=paving[j];
    if((b>y)!==(d>y)&&x<(c-a)*(y-b)/(d-b)+a)inside=!inside;
  }
  return inside;
}
function clearRoad(a,b){
  for(let i=1;i<40;i++)if(!onRoad(mix(a,b,i/40)))return false;
  return true;
}
function route(a,b){
  if(clearRoad(a,b))return [b];
  // Only the narrow southern approach and the ferry bend need intermediate steps.
  const joins=[[222,451],[287,417],[231,344],[226,475]];
  for(const m of joins)if(clearRoad(a,m)&&clearRoad(m,b))return [m,b];
  for(const m of joins)for(const n of joins)
    if(clearRoad(a,m)&&clearRoad(m,n)&&clearRoad(n,b))return [m,n,b];
  return [];
}
function fieldMap(v){
  const c=v.chapter;
  const markers=Object.keys(sites).filter(k=>c.options["story_"+k]).map(k=>
    `<button class="pin pin-${k}" data-op="move:story_${k}" aria-label="Visit ${siteNames[k]}"><span>${siteNames[k]}</span></button>`).join("");
  return `<div class="stage"><div class="plate ${c.campaign.tone.toLowerCase()}">
    <canvas width="1060" height="1324" aria-label="The ferry district. Tap cobbles to walk or use the named destinations."></canvas>
    ${markers}
    </div><div class="maptools">${button("roads","Roads ↗")}${button("focus","◎ Centre")}</div>
    <div class="travelTip">${v.seat?"Following the party leader":c.dead?"Fallen":c.ending?"Take the road onward":"Tap the path to walk · Names to travel"}</div></div>`;
}
const art={};
for(const [name,file] of Object.entries({heroes:"heroes.png",cast:"cast.webp"})){
  art[name]=new Image();
  art[name].src="/"+file;
}
function ellipse(g,x,y,w,h,color){
  g.beginPath();g.ellipse(x,y,w,h,0,0,Math.PI*2);g.fillStyle=color;g.fill();
}
function figure(g,kind,x,y,height,glow,flip=false){
  const hero=typeof kind==="number", img=hero?art.heroes:art.cast;
  if(!img.naturalWidth)return;
  const [left,right]=hero?[kind/3,(kind+1)/3]:
    ({iona:[0,.23],guard:[.235,.484],ally:[.485,.755],local:[.757,1]})[kind];
  const sw=img.naturalWidth*(right-left), w=height*sw/img.naturalHeight;
  g.save();g.translate(x,y);
  ellipse(g,0,0,w*.62,height*.095,"#0d1015aa");
  if(glow){
    ellipse(g,0,0,w*.65,height*.112,glow);
    g.strokeStyle="#ffe6a1";g.lineWidth=1.6;g.stroke();
  }
  if(flip)g.scale(-1,1);
  g.drawImage(img,left*img.naturalWidth,0,sw,img.naturalHeight,-w/2,-height,w,height);
  g.restore();
}
let walk=null,frame=0;
function stopField(){
  cancelAnimationFrame(frame);
}
function mountField(v){
  stopField();
  const el=document.querySelector(".plate canvas");
  if(!el||tab!=="field")return;
  const c=v.chapter, reduced=matchMedia("(prefers-reduced-motion: reduce)").matches;
  const g=el.getContext("2d");
  g.setTransform(2,0,0,2,0,0);
  if(!walk||walk.id!==v.id)walk={id:v.id,place:c.place,at:sites[c.place],path:[],flip:false};
  const w=walk;
  function go(point){
    if(reduced){w.at=point;w.path=[];}
    else w.path=route(w.at,point);
  }
  if(c.place!==w.place){
    go(sites[c.place]);
    w.place=c.place;
  }
  el.onclick=e=>{
    if(v.seat||c.dead||busy)return;
    const box=el.getBoundingClientRect();
    const p=[530*(e.clientX-box.left)/box.width,662*(e.clientY-box.top)/box.height];
    for(const [key,xy] of Object.entries(sites)){
      if(c.options["story_"+key]&&length2d(p,[xy[0],xy[1]-26])<30)return run("move:story_"+key);
    }
    if(onRoad(p))go(p);
    else if(p[1]>205){
      const nearest=Object.values(sites).sort((a,b)=>length2d(p,a)-length2d(p,b))[0];
      go(nearest);
    }
  };
  document.querySelector('[data-op="focus"]').onclick=()=>go(sites[c.place]);
  let last=0;
  function draw(now){
    if(!el.isConnected||tab!=="field")return;
    frame=requestAnimationFrame(draw);
    if(now-last<(reduced?200:32))return;
    const dt=Math.min(70,now-last),t=reduced?0:now/1000;
    last=now;
    g.clearRect(0,0,530,662);
    if(w.path.length){
      const target=w.path[0],d=length2d(w.at,target);
      w.flip=target[0]<w.at[0];
      if(d<=dt*.28)w.at=w.path.shift();
      else w.at=mix(w.at,target,dt*.28/d);
      let a=w.at;
      for(const b of w.path){
        const count=Math.ceil(length2d(a,b)/12);
        for(let i=1;i<=count;i++){
          const [x,y]=mix(a,b,i/count);ellipse(g,x,y,2.5,1.6,"#ffffc1");
        }
        a=b;
      }
    }
    const [x,y]=w.at;
    const actors=[];
    if(!c.dead)actors.push([c.kin,x,y,73+(w.path.length?Math.sin(t*24)*2:0),"#27776cbd",w.flip]);
    if(c.joined)actors.push(["iona",x-32,y+17,66]);
    else if(!c.stolen)actors.push(["iona",358,426,61]);
    if(v.paired)actors.push(["ally",x+30,y+16,65]);
    if(!c.ending)actors.push(["guard",326,213,70]);
    const u=(Math.sin(t*.46)+1)/2;
    actors.push(["local",139+142*u,402+28*u,56,!1,Math.cos(t*.46)>0]);
    actors.sort((a,b)=>a[2]-b[2]).forEach(args=>figure(g,...args));
    for(let i=0;i<33;i++){
      const a=(i*111+t*9)%530,b=(i*43+t*15)%662;
      ellipse(g,a+Math.sin(t+i)*9,b,1.7,1,"rgba(255,222,135,"+(.5+.35*Math.sin(t*2+i))+")");
    }
    if(c.campaign.tone==="Dread"){
      g.strokeStyle="#c9e8ff65";g.lineWidth=1;g.beginPath();
      for(let i=0;i<90;i++){
        const a=(i*101+530-t*48%530)%530,b=(i*31+t*385)%662;
        g.moveTo(a,b);g.lineTo(a-2,b+12);
      }
      g.stroke();
    }
  }
  draw(performance.now());
}
