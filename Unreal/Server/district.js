"use strict";
// Walkable paving in the painted plate's 530 x 662 coordinate space.
// A waypoint never spends a turn. Landmark commands go through the normal move API.
const sites={chapel:[148,282],bridge:[294,260],quay:[222,352],ferry:[333,422]};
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
  const flood=c.campaign.law==="Rising water"&&!c.ending&&!c.flooded;
  const ready=v.bag.quest&&v.choices.some(a=>a.key==="resolve");
  const job=v.bag.quest;
  const route=job&&!v.seat&&job.dest!==v.camp;
  const aim=ready?"Finish road work · claim 1 seal":route?"Road work · "+v.towns[job.dest]:c.ending?"Continue along the regional roads":c.place==="bridge"?"Choose how to pass the collector":c.place==="ferry"?"Talk to Iona about the crossing":c.proof?"Take the names to the bridge":c.joined?"Search the chapel for the names":"Find the twelve missing passengers";
  const inspect=c.ending||c.place==="quay"?"inspect":"interact:"+c.place;
  const markers=Object.keys(sites).filter(k=>c.options["story_"+k]).map(k=>
    `<button class="pin pin-${k}" data-op="move:story_${k}" aria-label="Visit ${siteNames[k]}"><span>${siteNames[k]}</span></button>`).join("");
  return `<div class="stage"><div class="lens"><div class="plate ${c.campaign.tone.toLowerCase()}">
    <canvas width="1060" height="1324" aria-label="The ferry district. Tap cobbles to walk or use the named destinations."></canvas>
    ${!c.dead?'<button class="residentMark" data-op="resident" aria-label="Speak with the local resident"><span>…</span></button>':""}
    </div><div class="destinations">
    ${markers}
    ${c.options.story_explore?button("move:story_explore","Outskirts ↗","trailhead"):""}
    </div></div><button hidden class="nearAction" data-op="interact:quay"></button><div class="fieldGoal">${button(ready||route?"interact:work":c.ending?"roads":c.place==="quay"?"tab:quests":inspect,escapeText(aim)+" ›")}</div><div class="maptools">${button("camera","Wide")}${button("roads","Roads")}${button("focus","Centre")}${button(inspect,c.ending?"Epilogue":({ferry:"Talk to Iona",chapel:"Investigate",bridge:"Choices",quay:"Story"})[c.place],"primary")}</div>
    <div class="travelTip">${v.seat?"Following the party leader":c.dead?"Fallen":c.ending?"Take the road onward":flood?"Flood in "+(6-(c.tide||0))+" trips · up to −3 HP":"Drag to steer · Tap to walk"}</div>${encounter(v)}</div>`;
}
const art={};
for(const [name,file] of Object.entries({stride:"stride.webp",heroes:"heroes.png",cast:"cast.webp"})){
  art[name]=new Image();
  art[name].src="/"+file;
}
function ellipse(g,x,y,w,h,color){
  g.beginPath();g.ellipse(x,y,w,h,0,0,Math.PI*2);g.fillStyle=color;g.fill();
}
function figure(g,kind,x,y,height,glow,flip=false,step=null){
  const hero=typeof kind==="number", img=hero?art.heroes:art.cast;
  if(!img.naturalWidth)return;
  const [left,right]=hero?[kind/3,(kind+1)/3]:
    ({iona:[0,.23],guard:[.235,.484],ally:[.485,.755],local:[.757,1]})[kind];
  const sw=img.naturalWidth*(right-left), w=height*sw/img.naturalHeight;
  g.save();g.translate(x,y);
  // Soft cast shadow to the left of the sunlit actor.
  g.save();
  g.transform(1,0,.78,.43,0,0);
  const shade=g.createRadialGradient(0,-height*.38,0,0,-height*.38,height*.48);
  shade.addColorStop(0,"#1c1325a8");
  shade.addColorStop(1,"#1c132500");
  g.fillStyle=shade;
  g.fillRect(-height*.5,-height,height,height);
  g.restore();
  ellipse(g,0,0,w*.56,height*.085,"#0d101595");
  if(glow){
    ellipse(g,0,0,w*.65,height*.112,glow);
    g.strokeStyle="#ffe6a1";g.lineWidth=1.6;g.stroke();
  }
  if(flip)g.scale(-1,1);
  if(hero&&step!==null&&art.stride.naturalWidth){
    const side=art.stride.naturalWidth/4;
    g.drawImage(art.stride,step*side,kind*side,side,side,-height*.52,-height,height,height);
  }else g.drawImage(img,left*img.naturalWidth,0,sw,img.naturalHeight,-w/2,-height,w,height);
  g.restore();
}
let walk=null,frame=0,visibility=null;
function stopField(){
  World3D.stop();
  cancelAnimationFrame(frame);
  visibility?.disconnect();
  visibility=null;
}
function mountField(v,previous){
  stopField();
  const el=document.querySelector(".plate canvas");
  if(tab!=="field")return;
  const room=document.querySelector(".room canvas");
  if(room){walk=null;return mountInterior(v,room);}
  inside=null;
  const arena=document.querySelector(".nativeBoard canvas,.spanScene canvas");
  if(arena?.closest(".spanScene")&&World3D.enabled()&&World3D.mount(v,previous,arena))return;
  if(arena)return mountBattle(v,arena,previous);
  if(!el)return;
  if(World3D.enabled()&&World3D.mount(v,previous,el))return;
  const c=v.chapter, reduced=matchMedia("(prefers-reduced-motion: reduce)").matches;
  // Cap the overlay's backing store on phones. The painted plate stays full resolution.
  const scale=Math.min(2,Math.max(1,el.clientWidth*(reduced?1:1.6)*devicePixelRatio/530));
  el.width=Math.round(scale*530);
  el.height=Math.round(scale*662);
  const g=el.getContext("2d");
  g.setTransform(scale,0,0,scale,0,0);
  if(!walk||walk.id!==v.id)walk={id:v.id,place:c.place,at:sites[c.place],path:[],flip:false};
  const w=walk;
  if(w.camp!==v.camp){
    w.camp=v.camp;
    w.at=sites[c.place];w.path=[];w.place=c.place;
    w.eye=null;w.party={};w.speed=0;
  }
  function go(point){
    if(reduced){w.at=point;w.path=[];}
    else w.path=route(w.at,point);
  }
  if(c.place!==w.place){
    go(sites[c.place]);
    w.place=c.place;
  }
  const nearby=el.closest(".stage").querySelector(".nearAction");
  function highlight(key){
    w.path=[];
    inspectTarget(v,key);
  }
  // Keep controls outside the camera transform. Screen taps use its live inverse.
  const lens=el.closest(".lens"),plate=el.parentElement;
  const camera=lens.parentElement.querySelector('[data-op="camera"]');
  camera.hidden=reduced;
  function track(dt){
    if(reduced||w.overview)return;
    const z=1.6;
    const limitY=Math.max(0,(z-lens.clientHeight/plate.clientHeight)*50);
    w.eye=mix(w.eye||w.at,w.at,1-Math.exp(-dt/90));
    const offset=(x,size,limit=(z-1)*50)=>Math.max(-limit,Math.min(limit,z*(50-x*100/size)));
    plate.style.transform='translate('+offset(w.eye[0],530)+'%,'+offset(w.eye[1]-12,662,limitY)+'%) scale('+z+')';
  }
  function mode(){
    const follow=!reduced&&!w.overview;
    lens.classList.toggle("tracking",follow);
    if(!v.seat&&!c.dead&&!c.ending&&c.campaign.law!=="Rising water")
      lens.parentElement.querySelector(".travelTip").textContent=follow?"Drag to steer · Tap to walk":"Tap the path to walk · Names to travel";
    camera.textContent=follow?"Wide":"Follow";
    plate.style.transform="";
    w.eye=w.at;track(0);
  }
  camera.onclick=()=>{w.overview=!w.overview;mode();};
  mode();
  let hold=null,steer=null;
  function release(){hold=null;steer=null;}
  el.onpointerdown=e=>{
    if(!e.isPrimary||e.button!==0||v.seat||c.dead||busy)return;
    hold={id:e.pointerId,x:e.clientX,y:e.clientY};
    el.setPointerCapture(e.pointerId);
  };
  el.onpointermove=e=>{
    if(hold?.id!==e.pointerId||reduced||w.overview)return;
    const dx=e.clientX-hold.x,dy=e.clientY-hold.y,d=Math.hypot(dx,dy);
    if(d<9&&!steer)return;
    w.path=[];
    steer=d<9?[0,0]:[dx/Math.max(36,d),dy/Math.max(36,d)];
  };
  el.onlostpointercapture=el.onpointercancel=e=>{if(e.pointerId===hold?.id)release();};
  el.onpointerup=e=>{
    if(hold?.id!==e.pointerId)return;
    const dragged=!!steer;
    release();
    if(dragged)return;
    if(v.seat||c.dead||busy)return;
    const box=el.getBoundingClientRect();
    const p=[530*(e.clientX-box.left)/box.width,662*(e.clientY-box.top)/box.height];
    if(!c.ending){
      if(Math.abs(p[0]-326)<25&&p[1]>=132&&p[1]<=213)return highlight("bridge");
      if(!c.stolen&&!c.joined&&Math.abs(p[0]-358)<24&&p[1]>=345&&p[1]<=426)return highlight("ferry");
    }
    for(const [key,xy] of Object.entries(sites)){
      if(c.options["story_"+key]&&length2d(p,[xy[0],xy[1]-26])<30)return highlight(key);
    }
    if(c.options.story_chapel&&p[0]<175&&p[1]>112&&p[1]<258)return highlight("chapel");
    if(!c.ending&&c.options.story_bridge&&p[0]>305&&p[1]<235&&Math.abs(p[0]+p[1]-540)<63)return highlight("bridge");
    if(!c.ending&&c.options.story_ferry&&p[0]>355&&p[1]>310&&p[1]<423)return highlight("ferry");
    if(onRoad(p))go(p);
    else if(p[1]>205){
      const nearest=Object.values(sites).sort((a,b)=>length2d(p,a)-length2d(p,b))[0];
      go(nearest);
    }
  };
  document.querySelector('[data-op="focus"]').onclick=()=>go(sites[c.place]);
  const resident=document.querySelector(".residentMark");
  const stops=[[146,397],[157,331],[256,448],[274,305]];
  const stop=stops[v.routine.stop],origin=stops[previous?.routine?.stop]||stop;
  const arrival=performance.now();
  let last=performance.now(),visible=true;
  w.party ||= {};
  // Followers choose their own paved route when the leader rounds a corner.
  function follow(kind,side,dt){
    const f=w.party[kind] ||= {at:w.at};
    // At the edge of the quay tuck into a column instead of stacking on the hero.
    const slots=[[31*side,24],[0,38*side],[31*side,-21],[-25*side,32*side],
                 [0,-32*side],[-33*side,0],[19*side,13],[-19*side,-13]];
    const target=slots.map(([dx,dy])=>[w.at[0]+dx,w.at[1]+dy])
      .find(p=>onRoad(p)&&clearRoad(w.at,p)&&
        (side<0||!c.joined||length2d(p,w.party.iona.at)>23))||w.at;
    const point=length2d(f.at,target)<.25?target:route(f.at,target)[0]||f.at;
    const d=length2d(point,f.at);
    const amount=reduced?1:Math.min(1-Math.exp(-dt/(side<0?155:220)),dt*.32/Math.max(.01,d));
    if(Math.abs(point[0]-f.at[0])>1)f.flip=point[0]<f.at[0];
    f.at=reduced?target:mix(f.at,point,d<.25?1:amount);
    f.distance=(f.distance||0)+d*amount;
    const bounce=d>2&&!reduced?2*Math.abs(Math.sin(f.distance/11)):0;
    return [kind,...f.at,65+bounce,false,f.flip];
  }
  if("IntersectionObserver" in window){
    visibility=new IntersectionObserver(entries=>{visible=entries[0].isIntersecting;});
    visibility.observe(el);
  }
  function draw(now){
    if(!el.isConnected||tab!=="field")return;
    frame=requestAnimationFrame(draw);
    if(!visible||document.hidden||document.querySelector("#resident[open]")){release();last=now;return;}
    if(now-last<(reduced?200:steer||w.path.length?15:30))return;
    const dt=Math.min(70,now-last),t=reduced?0:now/1000;
    last=now;
    g.clearRect(0,0,530,662);
    const before=w.at;
    w.speed=steer||w.path.length?Math.min(.24,(w.speed||0)+dt*.0017):0;
    const step=w.speed*dt;
    if(steer){
      const [x,y]=w.at,dx=steer[0]*step,dy=steer[1]*step;
      for(const point of [[x+dx,y+dy],[x+dx,y],[x,y+dy]]){
        if(length2d(point,w.at)>0&&onRoad(point)&&clearRoad(w.at,point)){w.at=point;break;}
      }
    }else if(w.path.length){
      const target=w.path[0],d=length2d(w.at,target);
      if(d<=step)w.at=w.path.shift();
      else w.at=mix(w.at,target,step/d);
    }
    const moved=length2d(before,w.at);
    if(Math.abs(w.at[0]-before[0])>.01)w.flip=w.at[0]<before[0];
    w.distance=(w.distance||0)+moved;
    track(dt);
    if(w.path.length){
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
    if(!v.seat&&!c.dead&&!c.ending){
      const near=Object.keys(sites).find(k=>(c.options["story_"+k]||k===c.place&&k!=="quay")&&length2d(w.at,sites[k])<36);
      if(nearby.hidden===Boolean(near))nearby.hidden=!near;
      if(near&&nearby.dataset.target!==near){
        nearby.dataset.target=near;
        nearby.dataset.op="interact:"+near;
        nearby.textContent=(near===c.place?"Speak · ":"Visit · ")+siteNames[near];
      }
    }
    const actors=[];
    if(!c.dead)actors.push([c.kin,x,y,73,"#27776cbd",w.flip,moved&&!reduced?Math.floor(w.distance/16)%4:null]);
    if(c.joined)actors.push(follow("iona",-1,dt));
    else if(!c.stolen)actors.push(["iona",358,426,61]);
    if(v.paired)actors.push(follow("ally",1,dt));
    if(!c.ending)actors.push(["guard",326,213,70]);
    const u=(Math.sin(t*.46)+1)/2;
    if(resident){
      const [sx,sy]=mix(origin,stop,reduced?1:Math.min(1,(now-arrival)/1100));
      const px=sx+32*(u-.5),py=sy+9*(u-.5);
      actors.push(["local",px,py,56,false,Math.cos(t*.46)>0]);
      resident.style.left=px/530*100+"%";
      resident.style.top=(py-36)/662*100+"%";
    }
    actors.sort((a,b)=>a[2]-b[2]).forEach(args=>figure(g,...args));
    if(!c.ending&&!v.seat){
      for(const [kind,x,y,h] of actors){
        if(kind!=="guard"&&(kind!=="iona"||c.joined))continue;
        ellipse(g,x,y-h-8,10,10,"#142324ee");
        g.strokeStyle="#f3cd7c";g.lineWidth=1;g.stroke();
        g.font="bold 15px Georgia";g.fillStyle="#ffdf9c";g.textAlign="center";
        g.fillText(kind==="guard"?"!":"…",x,y-h-4);
      }
    }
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

// A distinct battle view for each ruleset. Only server-offered actions get hit targets.
function bridgeView(v){
  const c=v.chapter;
  const turn=(c.round-1)%3,hot=[[1],[0,2],[1,2]][turn];
  const lanes=["Cover","Span","Cargo"].map((name,i)=>{
    const key=i<c.lane?"story_left":"story_right";
    const possible=Math.abs(i-c.lane)===1&&c.options[key];
    const text=`<span>${i===c.lane?"You":possible?"Move":"Far"} · ${name}<br>${hot.includes(i)?"−"+(4+c.risk)+" HP":"Safe"}</span>`;
    return possible?button("move:"+key,text,hot.includes(i)?"unsafe":"safe"):
        `<div class="${hot.includes(i)?"unsafe":"safe"}">${text}</div>`;
  }).join("");
  return `<div class="spanScene">
    <canvas width="1000" height="1000" aria-label="Collector opposite your party on the bridge"></canvas>
    <button class="enemyTarget" data-op="interact:collector" aria-label="Inspect collector and choose action">Target</button>
    <div class="duel"><span>${v.hero} · ${c.hp} HP</span><span>Collector · ${c.enemy} HP</span></div>
    <div class="threat">${["Sweep across center","Hook both sides","Volley outside cover"][turn]} · ${4+c.risk} damage</div>
    <div class="targets">${lanes}</div></div>`;
}
function nativeView(v){
  return '<div class="nativeBoard"><canvas width="1060" height="700" aria-label="Five by three crossing"></canvas></div>';
}
function cell(i){
  const x=i%5,y=Math.floor(i/5);
  return [212+53*(x-y),78+27*(x+y)];
}
function drawNative(v,canvas,g,old,t){
  const board=canvas.parentNode;
  const active=v.tiles.indexOf("ABX"[v.turn]);
  const offsets={W:-5,S:5,A:-1,D:1};
  const actions={};
  for(const [k,n] of Object.entries(offsets))if(v.legal.includes(k))actions[active+n]=k;
  for(const [i,t] of [...v.tiles].entries()){
    const [x,y]=cell(i);
    const key=t==="X"&&v.legal.includes("X")?"X":actions[i];
    g.beginPath();g.moveTo(x-52,y);g.lineTo(x,y-26);g.lineTo(x+52,y);g.lineTo(x,y+26);g.closePath();
    g.fillStyle=key?"#369c88b8":i===active?"#bc9c50bf":"#05191d82";g.fill();
    g.strokeStyle=key?"#acffeb":"#d2be88";g.stroke();
    if(t==="#"||t==="!"){
      g.fillStyle="#ffd499";g.textAlign="center";g.font="bold 16px Georgia";
      g.fillText(t==="#"?"Gate":"Wire",x,y+4);
    }
    if(key&&!board.querySelector('[data-op="move:'+key+'"]')){
      const b=document.createElement("button");
      b.className="stepTile";
      b.dataset.op="move:"+key;
      b.setAttribute("aria-label",commands(v)[key]);
      b.textContent=({W:"↗",S:"↙",A:"↖",D:"↘",X:"Strike"})[key];
      b.style.left=x/530*100+"%";b.style.top=y/350*100+"%";
      board.append(b);
    }
  }
  for(const [i,token] of [...v.tiles].entries()){
    if(!"ABX".includes(token))continue;
    const start=old?.tiles.indexOf(token)??-1;
    const [x,y]=mix(cell(start<0?i:start),cell(i),Math.min(1,t*2));
    figure(g,({A:v.chapter.kin,B:"ally",X:"guard"})[token],x,y+4,68,i===active?"#ecc565":"",start>i,t<.5&&start!==i?Math.floor(t*8):null);
    const idx="ABX".indexOf(token);
    if(old)impact(g,x,y-45,old.hp[idx]-v.hp[idx],t);

  }
}
function impact(g,x,y,loss,t){
  if(!loss||t>=1||t<0)return;
  g.save();
  g.globalAlpha=Math.min(1,(1-t)*3);
  g.strokeStyle=loss>0?"#ffce80":"#92ffcb";
  g.lineWidth=3;
  for(let i=0;i<12;i++){
    const a=Math.PI*i/6,r=10+55*t;
    g.beginPath();g.moveTo(x+Math.cos(a)*r,y+Math.sin(a)*r);
    g.lineTo(x+Math.cos(a)*(r+12),y+Math.sin(a)*(r+12));g.stroke();
  }
  g.fillStyle=g.strokeStyle;g.strokeStyle="#211116";g.lineWidth=5;
  g.font="bold 29px Georgia";g.textAlign="center";
  const label=loss>0?"−"+loss:"+"+(-loss);
  g.strokeText(label,x,y-46*t);g.fillText(label,x,y-46*t);
  g.restore();
}
function mountBattle(v,canvas,previous){
  const g=canvas.getContext("2d");
  g.setTransform(2,0,0,2,0,0);
  const c=v.chapter, before=previous?.chapter;
  const sameBattle=v.tiles?previous?.tiles:before?.fighting&&before.round+1===c.round;
  const animate=sameBattle&&!matchMedia("(prefers-reduced-motion: reduce)").matches;
  const start=performance.now();
  function paint(){
    if(!canvas.isConnected||tab!=="field")return;
    const t=animate?Math.min(1,(performance.now()-start)/710):1;
    g.clearRect(0,0,530,500);
    if(v.tiles)return drawNative(v,canvas,g,animate?previous:null,t);
    const from=animate?before:c;
    const x=118+132*(from.lane+(c.lane-from.lane)*Math.min(1,t*2.5));
    const hit=from.enemy-c.enemy,loss=from.hp-c.hp;
    const surge=hit?Math.sin(Math.PI*Math.min(1,t*2.5)):0;
    const lunge=loss>0?Math.sin(Math.PI*Math.max(0,Math.min(1,(t-.39)*2.5))):0;
    figure(g,"guard",250+(x-250)*lunge*.42,176+80*lunge,113,"#b73133ae");
    if(c.joined)figure(g,"iona",75,242,84);
    if(v.paired)figure(g,"ally",413,241,88,c.aid?"#e3b64d":"");
    figure(g,c.kin,x+(250-x)*surge*.5,380-100*surge,129,"#1d8e84c9",from.lane>c.lane,
      from.lane!==c.lane&&t<.4?Math.floor(t*10):null);
    impact(g,250,131,hit,(t-.17)*1.3);
    impact(g,x,346,loss,(t-.51)*2.08);
  }
  function tick(){
    paint();
    if(animate&&performance.now()-start<710)frame=requestAnimationFrame(tick);
    else if(animate)paint();
  }
  tick();
  for(const img of Object.values(art))if(!img.complete)img.addEventListener("load",paint,{once:true});
}

const stops=[[16,17],[48,12],[84,21],[18,47],[52,50],[84,53],[16,80],[48,85],[83,79]];
function roadNetwork(v){
  const roads=[];
  for(const [i,links] of v.roads.entries()){
    const [x,y]=stops[i];
    for(let j=i+1;j<stops.length;j++){
      if(!(links&(1<<j)))continue;
      const [u,w]=stops[j];
      roads.push(`<line x1="${x}" y1="${y}" x2="${u}" y2="${w}" class="${i===v.camp||j===v.camp?"near":"far"}"/>`);
    }
  }
  return `<div class="atlas"><svg viewBox="0 0 100 100" preserveAspectRatio="none" aria-hidden="true">${roads.join("")}</svg>
    ${v.towns.map((town,i)=>{
      const key=String(i+1),reachable=v.legal.includes(key);
      const content=`<small>${key}</small>${escapeText(town)}<i>${reachable?"−"+v.costs[i]+" watch"+(v.costs[i]>1?"es":""):i===v.camp?"Here":""}</i>`;
      return reachable?button("move:"+key,content,"route"): `<div class="${i===v.camp?"here":""}">${content}</div>`;
    }).join("")}</div>`;
}
function placeRoads(){
  const atlas=document.querySelector(".atlas");
  if(!atlas)return;

  for(const [i,el] of Array.from(atlas.children).slice(1).entries()){
    el.style.left=stops[i][0]+"%";
    el.style.top=stops[i][1]+"%";
  }
}
function encounter(v){
  const resident=v.nearby[0];
  const moves=v.choices.filter(c=>["share","take","accept","resolve","abandon"].includes(c.key));
  return `<dialog id="resident"><div class="row">
  ${button("dismiss","Close")}</div>
  ${face(resident)}
  <small>Trust ${resident.trust} · ${v.routine.shift} · ${escapeText(v.routine.task)}</small>
  <p class="answer" aria-live="polite">“${escapeText(v.greeting)}”</p>
  <div class="actions topics">${button("topic:memory","Your story")}${button("topic:work","Your work")}${button("topic:road","The road")}</div>
  ${requestCard(v.request)}
  ${v.bag.quest&&!v.seat&&v.bag.quest.dest!==v.camp?button("interact:work","Plan the journey"):""}
  ${v.bag.quest||v.offer?`<p class="objective">${escapeText((v.bag.quest||v.offer).title)}</p>`:""}
  <div class="actions">${moves.map(c=>button("move:"+c.key,escapeText(c.label))).join("")}
  ${button("tab:talk","Speak freely")}</div></dialog>`;
}
function encounterControls(v){
  const dialog=document.querySelector("#resident");
  if(!dialog)return;
  dialog.addEventListener("click",event=>{
    const op=event.target.closest("button")?.dataset.op;
    if(op?.startsWith("topic:")){
      dialog.querySelector(".answer").textContent="“"+answer(v,op.split(":")[1])+"”";
      dialog.querySelectorAll('[data-op^="topic:"]').forEach(b=>b.setAttribute("aria-pressed",b.dataset.op===op));
    }else if(op)dialog.close();
  });
  dialog.addEventListener("close",()=>document.querySelector(".residentMark")?.focus({preventScroll:true}));
}
function stepHero(event){
  if(tab!=="field"||!state||state.seat||state.chapter.dead||(busy&&!refresh)||document.querySelector("dialog[open]"))return;
  const direction={ArrowUp:[0,-1],ArrowDown:[0,1],ArrowLeft:[-1,0],ArrowRight:[1,0]}[event.key];
  if(direction&&World3D.step(direction)){event.preventDefault();return;}
  if(direction&&state.chapter.trail){event.preventDefault();trailStep(direction);return;}
  if(direction&&inside?.step){event.preventDefault();inside.step(direction);return;}
  if(!walk||!direction||!document.querySelector(".plate"))return;
  event.preventDefault();
  const next=walk.at.map((value,i)=>value+direction[i]*25);
  if(onRoad(next)&&clearRoad(walk.at,next)){
    if(matchMedia("(prefers-reduced-motion: reduce)").matches)walk.at=next;
    else walk.path=[next];
  }
}
const memories=[
  "My son signed on for one trip. I still set his bowl on the millstone at dawn.",
  "I know each oar by the blister it gives me. That boat came back with twelve dry ones.",
  "I left willow bark for the prisoners. Somebody sent the little jar back full of river sand.",
  "A lamb will cross if you walk first. People need to see someone cross, too.",
  "They paid me to scrape twelve names off a page. I copied them onto my sleeve.",
  "The red thread on every third sail is mine. Follow it if the fog comes down.",
  "I made those chains for an anchor. Someone cut them into twelve lengths.",
  "The prints go down to the bank in pairs. One set comes back.",
  "I used to wave the boats through. Then they gave me a book and a price per head."
];
function face(local){
  return `<div class="closeup" data-face="${local.id}">
    <div></div><h2>${escapeText(local.resident)}<small>${escapeText(local.trade)} · ${escapeText(local.name)}</small></h2></div>`;
}
function answer(v,topic){
  const local=v.nearby[0],job=v.bag.quest||v.offer;
  if(topic==="memory")return memories[local.id];
  if(topic==="work")return v.routine.task+". "+(local.danger>=6?"We need a clear way out before sundown.":
    local.trust<0?"Keep your hands where I can see them.":local.food<5?"We are down to the sweepings.":
    local.decision==="share"?"Your loaf bought us another shift.":"Stay a moment. The river can wait.");
  if(topic==="road")return job?"Read the notice with me. "+job.title+".":
    local.trust<0?"You think I’d send another crew out with you?":v.chapter.ending?"There’s room to breathe on the river again.":
    v.chapter.proof?"Take the names to the bridge. Make him hear every one.":"Try the chapel. The stone below the bell sits crooked.";
  return v.greeting;
}
