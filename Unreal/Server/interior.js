"use strict";

// Points are in a 400 x 500 painted room. Only the server can offer an interaction.
const anchors={
  readbook:["Book",12,59], search:["Stone",84,59],descend:["Hatch",84,58],
  sun:["Sun",25,37],reed:["Reed",50,37],moon:["Moon",75,37],
  chest:["Chest",48,16],ascend:["Upstairs",50,91],bracegate:["Assist",80,37],
  quay:["Quay",32,91],bridge:["Bridge",69,91]
};
function interior(v){
  const c=v.chapter;
  const controls=Object.keys(c.options).map(id=>{
    const k=id.slice(6);
    if(!anchors[k])return "";
    const [name]=anchors[k];
    return `<button data-op="move:${id}" data-anchor="${k}" class="pin" aria-label="${escapeText(c.options[id])}"><span>${name}</span></button>`;
  }).join("");
  let hint="Inspect the book or lift the stone.";
  if(c.verse)hint="“"+c.verse+"”";
  if(c.passage)hint="The hatch has opened.";
  if(c.below)hint=c.gate?"The gate is open. Choose your crossing.":c.braced?"Your ally secured the ratchet.":"Tap the winch to review the risks.";
  if(c.below&&c.ledger&&!c.proof&&!c.gate)hint="The chest ledger needs a second signature. Look under the stone upstairs.";
  if(c.below&&c.braced&&!c.gate)hint="Your ally secured the ratchet. Turn the winch safely.";
  if(v.seat&&!c.ending&&!c.options.story_bracegate)hint=c.verse&&!c.below&&!c.passage?hint:"Following your party leader";
  if(c.ending)hint="The last fare · Epilogue";
  const pattern=!c.below&&c.verse&&!c.passage;
  const notes=pattern?[0,1,2].map(i=>`<b>${(c.bells||[])[i]||"—"}</b>`).join(""):"";
  return `<div class="interior">
    <div class="room ${c.below?"landing":"chapelHall"}">
    <canvas width="800" height="1000" aria-label="${escapeText(c.title)}"></canvas>
    ${controls}
    ${c.ending?button("roads","Continue on the roads","onward"):""}
    ${c.below&&!c.ending&&!v.seat?button("inspect",c.gate?"Boat":"Winch",c.gate?"review boat":"review"): ""}
    </div>
    <div class="inscription" aria-live="polite">${escapeText(hint)}
    ${pattern?`<div class="pattern">${notes}</div><small>${c.alarm?"Collector alerted · +2 HP":"Wrong sequence alerts the collector · +2 HP"}</small>`:""}
    </div></div>`;
}

let inside=null;
function mountInterior(v,canvas){
  const c=v.chapter,room=canvas.parentElement;
  for(const b of room.querySelectorAll("[data-anchor]")){
    const [,x,y]=anchors[b.dataset.anchor];
    b.style.left=x+"%";
    b.style.top=y+"%";
  }
  const g=canvas.getContext("2d");
  g.setTransform(2,0,0,2,0,0);
  const key=v.id+(c.below?"below":"chapel");
  if(!inside||inside.key!==key)inside={key,at:[200,348]};
  function paint(step=null,flip=false){
    if(!canvas.isConnected)return;
    g.clearRect(0,0,400,500);
    const [x,y]=inside.at;
    if(c.joined)figure(g,"iona",x-32,y+9,62);
    if(v.paired)figure(g,"ally",x+31,y+6,64);
    figure(g,c.kin,x,y,72,"#34684dcc",flip,step);
  }
  function walkTo([x,y]){
    const dest=[Math.max(101,Math.min(291,x)),Math.max(244,Math.min(397,y))];
    const from=inside.at,start=performance.now();
    cancelAnimationFrame(frame);
    function animate(now){
      const t=matchMedia("(prefers-reduced-motion: reduce)").matches?1:
        Math.min(1,(now-start)/Math.max(1,3*length2d(from,dest)));
      inside.at=mix(from,dest,t);
      paint(t<1?Math.floor(t*length2d(from,dest)/16)%4:null,dest[0]<from[0]);
      if(t<1)frame=requestAnimationFrame(animate);
    }
    animate(start);
  }
  if(!v.seat&&!c.ending){
    canvas.onclick=e=>{
      const box=canvas.getBoundingClientRect();
      walkTo([400*(e.clientX-box.left)/box.width,500*(e.clientY-box.top)/box.height]);
    };
    inside.step=dir=>walkTo(inside.at.map((a,i)=>a+dir[i]*24));
  }else inside.step=null;
  paint();
  for(const img of Object.values(art))if(!img.complete)img.addEventListener("load",()=>paint(),{once:true});
}
