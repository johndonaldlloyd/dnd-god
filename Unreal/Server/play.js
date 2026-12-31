"use strict";
const main=document.querySelector("main"), nav=document.querySelector("nav");
const note=text=>document.querySelector("footer").textContent=text;
const realms=["Highvale","Cinder March","Frosthold"];
const hooks=["Recover the stolen harvest.","Intercept the ash convoy.","Break the winter blockade."];
let state=null, busy=false, region=0, refresh=null;
const button=(op,label,style="")=>`<button data-op="${op}" class="${style}">${label}</button>`;
const input=(id,label)=>`<input aria-label="${label}" placeholder="${label}" id="${id}" autocomplete="off">`;
const value=id=>document.getElementById(id).value.trim();
async function api(op,data={}){
  const res=await fetch("/api",{method:"POST",headers:{"Content-Type":"application/json","X-Stillwater":"1"},
    body:JSON.stringify({op,...data})});
  if(!res.ok)throw res.status;
  return res.json();
}
function welcome(){
  disconnect();
  state=null;
  nav.innerHTML="";
  main.innerHTML=`<small>Cooperative campaigns</small><h1>Beyond the crossing</h1>
    <section><h2>Begin an expedition</h2>${button("register","Create account","primary")}
    <p></p><div class="row">${input("key","Existing account key")}${button("login","Sign in")}</div></section>`;
}
async function lobby(key){
  const {worlds}=await api("list");
  disconnect();
  state=null;
  nav.innerHTML=button("logout","Sign out");
  const select=(label,items,selected=0)=>`<label>${label}<select>${items.map((s,i)=>
    `<option value="${i}" ${i===selected?"selected":""}>${s}</option>`).join("")}</select></label>`;
  main.innerHTML=`${key?`<section>Save this private sign-in key before continuing. Anyone with it can access your games.
    <input readonly aria-label="Account key" value="${key}"></section>`:""}
    ${worlds.length?`<h2>Continue</h2><div class="row">${worlds.map(w=>button("open:"+w.id,
      (w.seat?"Guest":"Lead")+" · "+w.id.slice(0,6)+" · Turn "+w.version)).join("")}</div><br>`:""}
    <small>New expedition</small><h1>Choose a world</h1>
    <div class="cards">${realms.map((name,i)=>button("pick:"+i,
      `<span class="art"></span><strong>${name}</strong><em>${hooks[i]}</em>`,"r"+i)).join("")}</div>
    <section><div class="row"><label>Hero<input id="hero" maxlength="12" value="Sable"></label>
    ${select("Class",["Vanguard","Scout","Warden"],1)}${select("Ancestry",["Elf","Infernal","Dwarf"])}
    ${select("Past",["Courier","Outlaw","Keeper","Miner"])}${select("Color",["Teal","Amber","Crimson","Silver"])}
    ${select("Difficulty",["Story","Tactical","Brutal"],1)}</div>${button("create","Set forth →","primary")}</section>
    <div class="row"><label>Visiting hero<select id="home"><option value="">Local ally</option>
      ${worlds.filter(w=>!w.seat).map(w=>`<option value="${w.id}">Hero from ${w.id.slice(0,6)}</option>`).join("")}</select></label>${input("invite","One-use invitation")}${button("join","Join a friend")}</div>`;
  pick(region);
}
function pick(i){
  region=i;
  document.body.className="r"+i;
  main.querySelectorAll(".cards button").forEach((b,n)=>b.setAttribute("aria-pressed",String(i===n)));
}
async function read(id,version=-1){
  const v=await api("read",{id,version});
  if(!v)return;
  state=v;
  watch();
  document.body.className="r"+v.region;
  nav.innerHTML=button("home","Campaigns");
  const labels=v.tiles?{A:"Left",D:"Right",W:"Up",S:"Down",X:"Hit",G:"Guard",E:"End",U:"Open",T:"Disarm",K:"Smash",L:"Shade"}:{Y:"Assist"};
  const map=v.tiles?[...v.tiles].map(t=>({".":"·","#":"Gate","!":"Wire",A:"Lead",B:"Ally",X:"Foe"})[t]):v.nodes;
  const action=k=>button("move:"+k,`<kbd>${k}</kbd> ${labels[k]||""}`);
  main.innerHTML=`<small>Day ${v.day}　/　${v.hero}　/　${v.seat?"Guest":v.paired?"Lead + guest":"Solo"}　/　Turn ${v.version}</small>
    <h1>${realms[v.region]}</h1><div class="split"><section>
    ${v.tiles?`<h2>${["Lead","Ally","Foe"][v.turn]} · ${v.steps} steps</h2>HP　${v.hp.join(" / ")}`:"<small>Field map</small>"}
    <div class="map ${v.tiles?"battle":""}">${map.map((n,i)=>!v.tiles&&v.legal.includes(String(i+1))?
      button("move:"+(i+1),n):`<span class="${v.position===i?"here":""}">${n}</span>`).join("")}</div>
    <div class="actions">${[...v.legal].map(action).join("")||(v.paired?"Waiting for your companion or end of journey.":"No further actions.")}</div></section>
    <section id="journal"></section></div>
    <details><summary>Party & checkpoints</summary><p>World ${id.slice(0,6)} · Saved at turn ${v.version}</p>
    ${v.paired?button("move:leave",v.seat?"Leave party":"Dismiss guest"):button("invite","Create invitation")}
    <div id="code"></div>${v.seat?"":`<div class="row">${input("target","Earlier turn number")}${button("restore","Restore solo")}</div>`}</details>`;
  const journal=document.getElementById("journal");
  for(const line of [...v.lines,...(v.help?["Guest assistance ready."]:[])]){
    const p=document.createElement("p");p.textContent=line;journal.append(p);
  }
  const local=v.nearby[0];
  const job=v.bag.quest||v.offer;
  const dialogue=document.createElement("section");
  dialogue.innerHTML=`<small>${local.resident} · ${local.trade} · Trust ${local.trust}</small>
    <p>${v.greeting}</p>
    ${job?`<p>${v.bag.quest?"Underway":"Request"} · ${job.title} (${job.dest+1})</p>`:""}<div class="row">${v.choices.map(c=>button("move:"+c.key,c.label)).join("")}</div>`;
  if(v.tiles){
    dialogue.innerHTML=v.paired?"Ally controlled by guest":
      `<small>Ally orders · ${v.bag.stance||"advance"}</small><div class="row">${v.choices.map(c=>button("move:"+c.key,c.label)).join("")}</div>`;
  }
  main.append(dialogue);
  for(const adviser of v.council){
    const p=document.createElement("p");
    p.textContent=`${adviser.name} (${adviser.bond}) · ${adviser.line}`;
    dialogue.append(p);
  }
  const road=document.createElement("details");
  const title=document.createElement("summary");
  title.textContent=local.name+" · Nearby settlements";
  road.append(title);
  for(const r of v.nearby){
    const row=document.createElement("p");
    row.textContent=`${r.name} · ${r.resident}, ${r.trade} · ${r.food} food · ${r.danger} threats · ${r.visits} visits · Trust ${r.trust} · ${r.history.join(" ")}`;
    road.append(row);
  }
  main.append(road);
  const c=v.civilians;
  const watchPanel=document.createElement("section");
  watchPanel.innerHTML=`<small>Settlement watch</small><p>${c?"Day "+c.day+" · "+c.report:"Optional · Let towns forage, patrol and train every hour while away."}</p>
    ${v.seat?"":button("move:clock",c?.running?"Pause watch":"Start watch")}`;
  if(c){
    const towns=document.createElement("details");
    towns.innerHTML="<summary>Road reports · nearest first</summary>";
    for(const town of c.towns){
      const row=document.createElement("p");
      row.textContent=`${town.name} · ${town.food} food · ${town.danger} threats · ${town.trained} veterans`;
      towns.append(row);
    }
    watchPanel.append(towns);
  }
  main.append(watchPanel);
  const pass=v.passport;
  const perks=document.createElement("p");
  perks.textContent=(v.paired?`${v.visitor} · Visiting at level ${pass.level} ${v.seat?"(home "+v.home+")":""} · `:"")+
    `Passport · ${pass.credits}/12 lessons ${pass.banner?"⚑ Pathfinder":""} · Survival +${pass.survival}`;
  journal.append(perks);
  if(v.tiles)journal.textContent+=" Lead and ally face the foe. Use the action keys to move or strike.";
}
async function run(op){
  if(busy&&!refresh)return;
  // A background read must never swallow a click or replay it on a different turn.
  if(refresh){
    const before=state;
    await refresh;
    if(before!==state){note("Party state changed. Choose again.");return;}
    if(busy)return;
  }
  busy=true;
  if(op!=="poll")note("");
  const [cmd,arg]=op.split(":");
  try{
    if(cmd==="home")await lobby();
    if(cmd==="register")await lobby((await api(cmd)).key);
    if(cmd==="login"){await api(cmd,{key:value("key")});await lobby();}
    if(cmd==="logout"){await api(cmd);welcome();}
    if(cmd==="pick")pick(Number(arg));
    if(cmd==="open")await read(arg);
    if(cmd==="create"||cmd==="join"){
      const data=cmd==="create"?{name:value("hero"),choices:[region,...Array.from(main.querySelectorAll("section select"),e=>Number(e.value))]}:{invite:value("invite"),home:value("home")};
      await read((await api(cmd,data)).id);
    }
    if(cmd==="invite"){
      const {invite}=await api(cmd,{id:state.id});
      document.getElementById("code").innerHTML=`<input readonly aria-label="Invitation" value="${invite}">`;
    }
    if(cmd==="poll")await read(state.id,state.version);
    if(cmd==="move"||cmd==="restore"){
      const action=cmd==="restore"?"restore "+value("target"):arg;
      if(cmd==="restore"&&!confirm("Return to this checkpoint and dismiss any guest?"))return;
      await api("move",{id:state.id,version:state.version,action,nonce:crypto.randomUUID().replaceAll("-","")});
      if(action==="leave"&&state.seat)await lobby();else await read(state.id);
    }
  }catch(e){
    if(e===401)welcome();
    else if(e===403&&state){state=null;await lobby();note("Party access ended.");}
    else if(e===409){await read(state.id);note("The turn changed. Choose again.");}
    else note(e===400?"Check the action or hero name (2–12 letters).":e===403?"Check your sign-in key or invitation.":"Connection interrupted. Retrying active games.");
  }finally{busy=false;}
}
document.addEventListener("click",e=>{const b=e.target.closest("button");if(b)run(b.dataset.op);});
document.addEventListener("keydown",e=>{
  if(e.repeat||e.ctrlKey||e.altKey||e.metaKey||e.target.matches("input,select"))return;
  const k=e.key.toUpperCase();
  if(k.length===1&&state?.legal.includes(k))run("move:"+k);
});
let socket=null, retry=null, pending=false;
function disconnect(){
  clearTimeout(retry);
  if(socket)socket.close();
  socket=null;
}
function sync(){
  if(!state||document.hidden)return;
  if(busy||refresh){
    if(!pending){
      pending=true;
      setTimeout(()=>{pending=false;sync();},100);
    }
    return;
  }
  refresh=run("poll").finally(()=>{refresh=null;});
}
function watch(){
  if(!state||socket)return;
  const ws=new WebSocket(location.origin.replace(/^http/,"ws")+"/live/"+state.id);
  socket=ws;
  ws.onmessage=e=>{
    if(socket===ws&&state&&JSON.parse(e.data).version>state.version)sync();
  };
  ws.onclose=()=>{
    if(socket!==ws)return;
    socket=null;
    sync();
    retry=setTimeout(watch,2500);
  };
}
document.addEventListener("visibilitychange",()=>{if(!document.hidden){watch();sync();}});
window.addEventListener("online",()=>{watch();sync();});
setInterval(sync,60000);
run("home");
