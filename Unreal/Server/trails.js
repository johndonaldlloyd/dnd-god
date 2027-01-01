"use strict";

function tileKey(n){return "story_tile"+String.fromCharCode(97+n);}
function homestead(v,previous){
  const c=v.chapter,t=c.trail,b=t.board;
  const x=n=>300+(n%5-Math.floor(n/5))*57;
  const y=n=>202+(n%5+Math.floor(n/5))*30;
  const cells=Array.from({length:25},(_,n)=>n).sort((a,b)=>y(a)-y(b));
  const tiles=[],props=[],buttons=[];
  const depth=t.depth||0;
  const name=t.route?escapeText(t.route.biome):depth?["","Pump gallery","Drowned court"][depth]:b.target==null?"Uncharted ground":t.inside?"Store room":["The dyer’s house","Orchard cottage","The lookout"][b.building];
  const goal=t.route?escapeText(t.route.name):depth===2?(c.crowns?.includes(t.site)?"Broken throne":"The regent"):depth===1?"Sluice gate":b.target==null?"Follow the lantern":t.inside?t.empty?"Empty stores":"Supplies":"Doorway";
  const groundColor=t.route?["#896438","#376b68","#63585a"][t.route.kind]:depth?["","#385e63","#52384f"][depth]:t.inside?"#85583c":["#708044","#8b743b","#597064"][b.tint];
  for(const n of cells){
    const a=x(n),d=y(n),target=n===b.target;
    if(n===t.hunter)props.push('<g class="pursuer">'+actorToken(a,d,235,"#c4392b")+"</g>");
    if(t.seen&&!t.seen.includes(n)){
      tiles.push(`<path transform="translate(${a} ${d})" d="M-57 0L0 -30L57 0L0 30Z" fill="url(#mist)" stroke="#344644"/>`);
      continue;
    }
    const prop=target&&t.route?null:target&&depth?8:target?t.inside?t.empty?null:4:b.building:b.blocked[n];
    const edge=n%5===0||n<5;
    if(t.inside&&edge){
      for(const dx of n===0?[-57,57]:[n<5?57:-57]){
      tiles.push(`<path d="M${a} ${d-30}l${dx} 30v-96l${-dx} -30z" fill="${dx>0?"#70412c":"#412a21"}" stroke="#b38558" stroke-width="4"/>`);}
    }
    const color=target?"#efc668":b.blocked[n]!=null?"#211e1866":"#edd39647";
    tiles.push(`<g transform="translate(${a} ${d})">
      <path d="M-57 0L0 30L57 0V21L0 51L-57 21Z" fill="#352b24" stroke="#604535"/>
      <path d="M-57 0L0 -30L57 0L0 30Z" fill="${!t.lit||t.lit.includes(n)?groundColor:"#424939"}" stroke="${color}" stroke-width="${target?4:1.5}"/>
      <path d="M-44 0L0 -23L44 0L0 23Z" fill="url(#grain)" opacity="${.25+(n*7%9)/20}"/>
      ${t.inside?'<path d="M-38 -10L19 20M-19 -20L38 10" stroke="#2d180d66" stroke-width="2"/>':""}</g>`);
    if(n===b.works)tiles.push(`<g transform="translate(${a} ${d})">
      <path d="M-41 4L0 24L41 4V-8L0 11L-41 -8Z" fill="#69452f" stroke="#ffc383" stroke-width="3"/>
      <path d="M-35 -13V7 M35 -13V7" stroke="#382514" stroke-width="7"/>
      <text y="-10" fill="#b1ffec" text-anchor="middle" font-size="21">◈</text></g>`);
    if(t.foe){
      const mark=(t.high.includes(n)?"▲":"")+(t.cover.includes(n)?"◈":"");
      tiles.push(`<text x="${a}" y="${d+7}" font-size="22" fill="#fff4c3" text-anchor="middle">${mark}</text>`);
      if(t.foe.at===n)props.push('<g class="adversary">'+actorToken(a,d,235,"#a62c30")+"</g>");
      if(t.foe.support===n)props.push(actorToken(a,d,235,"#ee9714"));
    }
    if(prop!=null&&!(t.foe&&target)){
      const size=target&&!t.inside?148:prop===4?73:101;
      props.push(`<ellipse cx="${a}" cy="${d}" rx="41" ry="16" fill="#14130b72"/>
        <svg x="${a-size/2}" y="${d-size+12}" width="${size}" height="${size}" viewBox="${prop%3*400} ${Math.floor(prop/3)*400} 400 400" overflow="hidden"><image href="/homestead.webp" width="1200" height="1200"/></svg>`);
    }
    if(n===t.at){
      if(c.joined)props.push('<g class="companion">'+actorToken(a+(c.formation==="flank"?42:-30),d-9,0,"#428f93")+"</g>");
      props.push(`<g class="traveller"><ellipse cx="${a}" cy="${d}" rx="27" ry="13" fill="#0e2323b0" stroke="#7efcdd" stroke-width="3"/>
       <svg x="${a-37}" y="${d-88}" width="74" height="90" viewBox="${c.kin*100} 0 100 150" overflow="hidden"><image href="/heroes.png" width="300" height="150" preserveAspectRatio="none"/></svg></g>`);
    }
    if(c.options[tileKey(n)])buttons.push(`<button class="step" data-x="${a/6}" data-y="${d/5}" data-op="move:${tileKey(n)}" aria-label="${target?goal:c.options[tileKey(n)]}"></button>`);
  }
  // Place the interaction above the feet, leaving the ground tile available for movement.
  function target(n,key,label){
    if(n==null||t.seen&&!t.seen.includes(n))return;
    buttons.push(`<button class="step worldTarget" data-x="${x(n)/6}" data-y="${(y(n)-(key.startsWith("clear")?0:64))/5}" data-op="interact:${key}">${label}</button>`);
  }
  if(t.foe){
    target(t.foe.at,"enemy","Target");
    if(c.options.story_disrupt)target(t.foe.support,"archer","Archer");
  }else if(!v.seat){
    for(const cell of Object.keys(b.blocked).map(Number)){
      if(c.options["story_clear"+String.fromCharCode(97+cell)])
        target(cell,"clear"+String.fromCharCode(97+cell),"Clear");
    }
    target(t.hunter,"hunter","Hunter");
    if(b.target!==t.hunter)target(b.target,"site",b.target!==t.at?"Go here":c.options.story_enter?"Enter":c.options.story_salvage?"Loot":"Inspect");
  }
  let warning="",tracks="";
  if(t.pursuit){
    const next=t.pursuit.next;
    warning=next==null?"Cornered · fight or slip away":`Hunter · ${t.pursuit.distance} steps away · moves after you`;
    if(next!=null&&t.seen?.includes(next)){
      const [u,w]=ground(next);
      tracks=`<path d="M${u} ${w-26}l49 26 -49 26 -49 -26Z" fill="#c8352855" stroke="#ffb292" stroke-width="4" stroke-dasharray="7 5"/>`;
    }
  }
  if(t.drop){
    const {at,count}=t.drop;
    const [u,w]=ground(at);
    props.push(`<g transform="translate(${u} ${w})" class="drop">
      <ellipse rx="42" ry="18" fill="#ffb12150" stroke="#ffe58e" stroke-width="3"/>
      <path d="M-25 0L-30 -65H30L25 0Z" fill="#ffcc452e"/>
      <g stroke="#fff1ac" stroke-width="2">
      <path fill="#e58524" d="M-22 -28L-8 -20L0 2L-18 -5Z M24 -36L23 -11L1 2L8 -22Z"/>
      <path fill="#ffce58" d="M0 -51L12 -27L0 0L-10 -29Z"/>
      <path fill="#fff3bd" d="M0 -51L2 -27L-10 -29Z"/></g></g>`);
    buttons.push(`<button class="step worldTarget lootTag" data-x="${u/6}" data-y="${(w-18)/5}" data-op="interact:loot">◆ ×${count}</button>`);
  }
  const act=k=>c.options[k]?button("move:"+k,c.options[k],"primary"):"";
  const breadcrumb=t.route?"Crossing":depth?"Yard › Store room › "+name:t.inside?"Yard › Store room":"Outskirts";
  const tactics=Object.keys(c.options).filter(k=>!k.startsWith("story_tile")&&!k.startsWith("story_clear")).map(act).join("");
  const obstacles=Object.keys(c.options).filter(k=>k.startsWith("story_clear")).map(k=>button("interact:"+k.slice(6),c.options[k])).join("");
  const moves=Object.keys(c.options).filter(k=>k.startsWith("story_tile")).map(act).join("");
  return `<section class="yard"><small>${escapeText(v.nearby[0].name)} · ${breadcrumb}</small>
    <h2>${t.foe?escapeText(t.foe.name)+" · "+t.foe.hp+" HP":name}</h2>
    ${t.foe?`<small>You · ${c.hp} HP　▲ Height +2 attack　◈ Cover −2 damage</small>`:""}${t.foe?.intent?`<p class="objective">${escapeText(t.foe.intent)}</p>`:""}${warning?`<p class="pursuitNote" role="status">${warning}</p>`:""}<div class="plot${!v.seat&&!t.foe?" roaming":""}"><svg viewBox="0 0 600 500" aria-hidden="true">
    <defs><linearGradient id="mist" x2="0" y2="1"><stop stop-color="#263c40"/><stop offset="1" stop-color="#0d1c22"/></linearGradient><pattern id="grain" width="21" height="15" patternUnits="userSpaceOnUse"><path d="M3 5l6 2M14 11l4 -1" stroke="#f7d590" stroke-width="2"/><circle cx="11" cy="4" r="1.7" fill="#211a18"/></pattern></defs>
    ${tiles.join("")}${tracks}<polyline class="walkLine" fill="none" stroke="#fff4a3" stroke-width="7" stroke-linecap="round" stroke-dasharray="2 13"/>${props.join("")}${exchangeEffects(v,previous)}
    <path visibility="${b.target==null?"hidden":"visible"}" d="M${x(b.target)-11} ${y(b.target)-7}l11 12 11 -12" fill="none" stroke="#ffe59b" stroke-width="6"/></svg>
    ${buttons.join("")}</div>${!v.seat&&!t.foe?'<div class="walkHint">Tap a tile or drag a route · Release to walk</div>':""}<div class="actions">${tactics||"Following the party leader"}</div></section>
    <section class="episode"><div class="prose"><small>Field notes · ${t.seen?.length??25}/25 mapped</small><h2>${t.foe?"Round "+t.foe.round:goal}</h2>
    ${c.joined?`<p>Iona · ${c.formation==="screen"?"Shield line":c.formation==="flank"?"Flanking":"Following"}${t.foe?" · One order per round":""}</p>`:""}
    ${t.foe?`<div class="actions">${moves}</div>`:`<p>${b.target==null?"Walk into the light to uncover nearby tiles or survey the entire floor.":t.route?"Walk to the marked exit. Travel costs apply when you cross.":depth?"Reach the gold marker. Return upstairs at any time outside combat.":t.inside&&t.empty?"A narrow stair leads below the empty shelves.":"Walk to the gold marker to "+(t.inside?"check the supplies.":"enter the building.")}</p>`}
    ${depth===2?"<p>The regent deals +2 damage when starting a turn at 8 HP or less.</p>":""}
    ${t.hunter!=null?"<p>Patrol nearby. Each move draws the hunter closer. You can slip away if cornered.</p>":""}
    
    ${t.drop?"<p>Unclaimed shards go to your forge when you leave this floor.</p>":""}
    ${obstacles?`<details><summary>Nearby obstacles</summary><div class="actions">${obstacles}</div></details>`:""}
    ${b.works!=null?"<p>◈ Barricade · stand here to block 2 damage.</p>":""}
    <blockquote>${escapeText(c.log.at(-1))}</blockquote><p>Rosehip tonics × ${c.tonics??1}</p>
    ${!t.foe&&b.target!=null&&c.options[tileKey(b.target)]?button("move:"+tileKey(b.target),"Walk to "+goal.toLowerCase()):""}</div></section>`;
}
function trailStep(direction){
  const t=state.chapter.trail,n=t.at+direction[0]+5*direction[1];
  if(Math.abs(n%5-t.at%5)<=1&&state.chapter.options[tileKey(n)])run("move:"+tileKey(n));
}

// Use the same projected coordinates for movement, targeting and camera transitions.
function ground(n){
  return [300+57*(n%5-Math.floor(n/5)),202+30*(n%5+Math.floor(n/5))];
}
function sameFloor(p,t){
  return p&&t&&p.seed===t.seed&&p.inside===t.inside&&(p.depth||0)===(t.depth||0);
}
function trailPath(t,start,end){
  const queue=[[start]],seen=new Set([start]);
  for(const path of queue){
    const n=path.at(-1);
    if(n===end)return path;
    for(const m of [n+1,n-1,n+5,n-5]){
      if(m<0||m>=25||Math.abs(m%5-n%5)>1||seen.has(m)||m in t.board.blocked||m===(t.pursuit?t.hunter:undefined)||
         (t.seen&&!t.seen.includes(m)))continue;
      queue.push([...path,m]);seen.add(m);
    }
  }
  return [];
}
function dragRoute(plot,t){
  const line=plot.querySelector(".walkLine");
  let hold=null;
  plot.addEventListener("pointerdown",e=>{
    if(!e.isPrimary||e.button||e.target.closest(".worldTarget"))return;
    hold={id:e.pointerId,x:e.clientX,y:e.clientY};
  });
  function clear(){line.setAttribute("points","");hold=null;}
  plot.onpointercancel=clear;
  plot.onlostpointercapture=e=>{if(e.target===plot)clear();};
  plot.onpointermove=e=>{
    if(hold?.id!==e.pointerId)return;
    if(!hold.drag&&Math.hypot(e.clientX-hold.x,e.clientY-hold.y)<10)return;
    hold.drag=true;
    plot.setPointerCapture(e.pointerId);
    const box=plot.getBoundingClientRect();
    const x=((e.clientX-box.left)*600/box.width-300)/57,y=((e.clientY-box.top)*500/box.height-202)/30;
    const col=Math.round((x+y)/2),row=Math.round((y-x)/2),n=row*5+col;
    const path=col>=0&&row>=0&&col<5&&row<5&&state.chapter.options[tileKey(n)]?trailPath(t,t.at,n):[];
    hold.end=path.at(-1);
    line.setAttribute("points",path.map(ground).join(" "));
  };
  plot.onpointerup=e=>{
    if(e.pointerId!==hold?.id)return;
    const end=hold.end;
    clear();
    if(end!=null)run("move:"+tileKey(end));
  };
}
function positionTrail(v,previous){
  for(const b of main.querySelectorAll(".step[data-x]")){
    b.style.left=b.dataset.x+"%";
    b.style.top=b.dataset.y+"%";
  }
  const t=v.chapter.trail,p=previous?.chapter.trail,plot=main.querySelector(".plot");
  if(plot&&!t.foe&&!v.seat)dragRoute(plot,t);
  if(!previous||tab!=="field"||(!p&&!t)||matchMedia("(prefers-reduced-motion: reduce)").matches)return;
  if(!sameFloor(p,t)){
    const inward=!p||t&&(t.depth||0)+(t.inside?1:0)>(p.depth||0)+(p.inside?1:0);
    (plot||main.querySelector(".lens"))?.animate([
      {opacity:.45,transform:inward?"translateY(18px) scale(.94)":"translateY(-12px) scale(1.07)"},
      {opacity:1,transform:"none"}],{duration:330,easing:"ease-out"});
    return;
  }
  if(p.hunter!=null&&t.hunter!=null&&p.hunter!==t.hunter){
    const [a,b]=ground(p.hunter),[x,y]=ground(t.hunter);
    plot.querySelector(".pursuer")?.animate([{transform:`translate(${a-x}px,${b-y}px)`},{transform:"none"}],
      {duration:300,delay:160,fill:"backwards",easing:"ease-out"});
  }
  if(p.foe&&t.foe&&p.foe.at!==t.foe.at){
    const [a,b]=ground(p.foe.at),[x,y]=ground(t.foe.at);
    plot.querySelector(".adversary")?.animate([{transform:`translate(${a-x}px,${b-y}px)`},{transform:"none"}],
      {duration:260,delay:580,fill:"backwards",easing:"ease-out"});
  }
  if(t.at===p.at)return;
  const path=trailPath(t,p.at,t.at);
  if(path.length<2)return;
  const [x,y]=ground(t.at);
  const frames=path.map(n=>{
    const [a,b]=ground(n);
    return {transform:`translate(${a-x}px,${b-y}px)`};
  });
  const duration=Math.min(1100,160*(frames.length-1));
  plot.querySelector(".traveller")?.animate(frames,duration);
  plot.querySelector(".companion")?.animate(frames,{duration,delay:95,fill:"backwards"});
}
function actorToken(a,d,col,color){
  return `<ellipse cx="${a}" cy="${d}" rx="31" ry="12" fill="${color}" stroke="#ffc773"/>
    <svg x="${a-28}" y="${d-88}" width="56" height="88" viewBox="${col} 0 240 400" overflow="hidden"><image href="/cast.webp" width="1000" height="400" preserveAspectRatio="none"/></svg>`;
}

// Animate only consecutive authoritative snapshots of this encounter.
function exchangeEffects(v,previous){
  const c=v.chapter,t=c.trail,p=previous?.chapter.trail;
  if(!sameFloor(p,t)||!p.foe||!t)return "";
  const killed=!t.foe&&[c.cleared,c.keys,c.crowns][t.depth||0]?.includes(t.site);
  const dealt=killed?p.foe.hp:p.foe.hp-(t.foe?.hp??p.foe.hp);
  const taken=previous.chapter.hp-c.hp;
  const disrupted=p.foe.support!=null&&t.foe&&t.foe.support==null;
  if(!dealt&&!taken&&!disrupted)return "";
  const calm=matchMedia("(prefers-reduced-motion: reduce)").matches;
  function shot(from,to,amount,enemy,delay){
    const [x,y]=ground(from),[u,w]=ground(to),color=enemy?"#ff9981":"#fff0a2";
    const angle=Math.atan2(w-y,u-x)*180/Math.PI;
    const start=delay+"ms",hit=delay+235+"ms";
    const bolt=calm?"":`<g opacity="0">
      <animate attributeName="opacity" values="0;1;1;0" dur="260ms" begin="${start}"/>
      <animateTransform attributeName="transform" type="translate" from="${x} ${y-45}" to="${u} ${w-45}" dur="250ms" begin="${start}"/>
      <path transform="rotate(${angle})" d="M-55 -2 L-9 -3 L-12 -8 L5 0 L-12 8 L-9 3 L-55 2Z" fill="${color}"/></g>
      <circle cx="${u}" cy="${w-45}" r="0" stroke="${color}" fill="none" stroke-width="5">
      <animate attributeName="r" from="5" to="42" begin="${hit}" dur="240ms"/>
      <animate attributeName="opacity" from="1" to="0" begin="${hit}" dur="240ms"/></circle>`;
    return bolt+`<text class="hitNumber" x="${u}" y="${w-105}" fill="${color}" opacity="0">
      <animate attributeName="opacity" values="1;1;1;0" begin="${calm?"0ms":hit}" dur="1150ms"/>
      ${calm?"":`<animate attributeName="y" from="${w-94}" to="${w-134}" begin="${hit}" dur="1150ms"/>`}
      ${amount?"−"+amount:"Disrupted"}</text>`;
  }
  return `<g class="exchange" pointer-events="none">
    ${killed&&!calm?`<g>${actorToken(...ground(p.foe.at),235,"#a62c30")}<animate attributeName="opacity" values="1;1;0" dur="540ms" fill="freeze"/></g>`:""}
    ${dealt?shot(p.at,p.foe.at,dealt,false,0):""}
    ${disrupted?shot(p.at,p.foe.support,0,false,0):""}
    ${taken?shot(p.foe.at,t.at,taken,true,dealt||disrupted?370:190):""}</g>`;
}
