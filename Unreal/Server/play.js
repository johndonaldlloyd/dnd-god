"use strict";
const revision=document.querySelector('meta[name="build"]').content;
document.querySelector("#build").textContent="Build "+revision.slice(0,8);
let selectedModel="offline";
const main=document.querySelector("main"), nav=document.querySelector("nav");
const note=text=>document.querySelector("footer").textContent=text;
const realms=["Highvale","Cinder March","Frosthold"];
const hooks=["Recover the stolen harvest.","Intercept the ash convoy.","Break the winter blockade."];
let state=null, busy=false, region=0, refresh=null;
const button=(op,label,style="")=>`<button data-op="${op}" class="${style}">${label}</button>`;
const input=(id,label)=>`<input aria-label="${label}" placeholder="${label}" id="${id}" autocomplete="off">`;
const value=id=>document.getElementById(id).value.trim();
async function api(op,data={}){
  const res=await fetch("/api",{method:"POST",headers:{"Content-Type":"application/json","X-Stillwater":"1","X-Revision":revision},
    body:JSON.stringify({op,...data})});
  if(res.status===412){location.reload();throw 412;}
  if(!res.ok)throw res.status;
  return res.json();
}
function welcome(){
  stopField();walk=null;inside=null;
  document.body.className="titleScreen";
  disconnect();
  selectedModel="offline";
  resetPlan();
  dialogue.clear();
  state=null;
  nav.innerHTML="";
  main.innerHTML=`<small>Cooperative campaigns</small><h1>Beyond the crossing</h1>
    <section class="opening"><h2>Begin an expedition</h2>${button("register","Create account","primary")}
    <p></p><div class="row">${input("key","Existing account key")}${button("login","Sign in")}</div></section>`;
}
async function lobby(key){
  const {worlds}=await api("list");
  stopField();walk=null;inside=null;
  disconnect();
  state=null;
  nav.innerHTML=button("logout","Sign out");
  const select=(label,items,selected=0)=>`<label>${label}<select>${items.map((s,i)=>
    `<option value="${i}" ${i===selected?"selected":""}>${s}</option>`).join("")}</select></label>`;
  main.innerHTML=`${key?`<section>Save this private sign-in key before continuing. Anyone with it can access your games.
    <input readonly aria-label="Account key" value="${key}"></section>`:""}
    ${worlds.length?`<h2>Continue</h2><div class="row">${worlds.map(w=>button("open:"+w.id,
      (escapeText(w.title)+" · "+(w.seat?"Guest":"Lead"))+" · "+w.id.slice(0,6)+" · Turn "+w.version)).join("")}</div><br>`:""}
    <small>New expedition</small><h1>Choose a world</h1>
    <div class="cards">${realms.map((name,i)=>button("pick:"+i,
      `<span class="art"></span><strong>${name}</strong><em>${hooks[i]}</em>`,"r"+i)).join("")}</div>
    ${sessionZero()}<section id="sheet"><div id="preview"></div><div class="row"><label>Hero<input id="hero" maxlength="12" value="Sable"></label>
    ${select("Class",["Vanguard","Scout","Warden"],1)}${select("Ancestry",["Elf","Infernal","Dwarf"])}
    ${select("Past",["Courier","Outlaw","Keeper","Miner"])}${select("Color",["Teal","Amber","Crimson","Silver"])}
    ${select("Difficulty",["Story","Tactical","Brutal"],1)}</div><div class="row">${select("Vow",vows)}${select("Temperament",traits)}</div>
    ${button("create","Set forth →","primary")}</section>
    <div class="row"><label>Visiting hero<select id="home"><option value="">Local ally</option>
      ${worlds.filter(w=>!w.seat).map(w=>`<option value="${w.id}">Hero from ${w.id.slice(0,6)}</option>`).join("")}</select></label>${input("invite","One-use invitation")}${button("join","Join a friend")}</div>`;
  document.getElementById("sheet").oninput=preview;
  pick(region);
}
function pick(i){
  region=i;
  pitch(i);
  preview();
  document.body.className="r"+i;
  main.querySelectorAll(".cards button").forEach((b,n)=>b.setAttribute("aria-pressed",String(i===n)));
}
let tab="field";
// Inspecting a target is local. Only a second, explicit action reaches the turn API.
function inspectTarget(v,key){
  const c=v.chapter,t=c.trail,card=document.querySelector("#interaction");
  if(!card||tab!=="field"||v.phase!==0)return;
  let title,body,keys=[],extra="",road="";
  if(/^advice[01]$/.test(key)){
    const member=v.council[Number(key.at(-1))];
    title=member.name+" · Bond "+member.bond;
    body=member.line;
    road=button("tab:quests","Review our objectives");
  }else if(key==="work"&&v.bag.quest&&!c.fighting&&!t&&!v.seat){
    const job=v.bag.quest,id=String(job.dest+1);
    title=job.title;
    const finish=v.choices.find(a=>a.key==="resolve");
    body=finish?"You have arrived. Collect your reward here.":"Destination · "+v.towns[job.dest];
    road=finish?button("commit:resolve",escapeText(finish.label)):
      v.legal.includes(id)?button("commit:"+id,"Travel · "+v.costs[job.dest]+" watches"):button("roads","Show the road network");
  }else if(key==="collector"&&c.fighting){
    title="Collector · "+c.enemy+" HP";
    body=v.seat?"Support the party leader.":"Choose an action or close to change lanes. The collector attacks after your move.";
    keys=["strike","skill","drop","brace","assist","retreat"];
  }else if(t){
    if(key==="loot"&&t.drop){
      title=t.drop.name+" · "+t.drop.count+" forge shard"+(t.drop.count===1?"":"s");
      body="Collect now to use at the forge. Leaving this floor collects them automatically.";
      keys=["collect"];
    }else if(/^clear[a-y]$/.test(key)&&c.options["story_"+key]){
      title="Open a shortcut";
      body="Clear this obstacle and turn the debris into low cover. You can build once per floor. Standing on it blocks 2 damage.";
      keys=[key];
    }else if(key==="enemy"&&t.foe){
      title=t.foe.name+" · "+t.foe.hp+" HP";
      body=t.foe.intent||"Every third attack hits harder.";
      keys=["shoot","disrupt","screen","flank","escape"];
    }else if(key==="archer"&&t.foe?.support!=null){
      title="Supporting archer";body="Adds 2 damage to incoming attacks.";keys=["disrupt"];
    }else if(key==="hunter"&&t.hunter!=null){
      title="Toll hunter";body="The patrol closes in when you move.";keys=["challenge","slip","waittrail"];
    }else if(key==="site"&&!t.foe&&t.board.target!=null){
      const at=t.at===t.board.target;
      title=t.route?.name||(t.depth?"Vault":t.inside?"Store room":"Doorway");
      body=at?(c.log.at(-1)||"You are here."):"Walk to the gold marker first."+(t.hunter!=null?" The hunter will advance.":"");
      keys=at?["enter","salvage","deeper","challenge","gather","cross","backtrack"]:[tileKey(t.board.target).slice(6)];
    }else return;
  }else if(key in sites&&!c.fighting){
    const here=c.place===key;
    title=here?c.title:siteNames[key];
    if(here){
      body=c.text;
      const last=c.log.at(-1);
      if(last&&last!==c.title&&last!==body)body+=" "+last;
      keys=["listen","pressure","promise","confide","testify","signal","unlock","fight"];
      if(c.options.story_quay)keys.push("quay");
    }else{
      body=({chapel:"Investigate the missing names.",ferry:"Visit the ferry house.",bridge:"Meet the collector. You can hear him out before deciding whether to fight.",quay:"Return to the district."})[key];
      if(c.options["story_"+key])keys=[key];
      else if(c.options.story_quay){keys=["quay"];body+=" Return to the quay first.";}
    }
    if(keys.some(k=>k in sites)&&c.campaign.law==="Rising water"&&!c.flooded)
      extra='<p class="risk">Flood in '+(6-(c.tide||0))+' trips · up to −3 HP</p>';
  }else return;
  const actions=keys.filter(k=>c.options["story_"+k]).map(k=>{
    const label=k in sites?"Travel to "+siteNames[k]:c.options["story_"+k];
    return button("commit:story_"+k,escapeText(label),["fight","challenge","pressure","unlock"].includes(k)?"risk":"");
  }).join("");
  card.innerHTML=`<div class="row"><small>${escapeText(sceneName(v))}</small>${button("dismiss","Close")}</div>
    <h2>${escapeText(title)}</h2><p>${escapeText(body)}</p>${extra}
    <div class="actions">${road||actions|| (v.seat?"Your party leader chooses the next move.":"No action available here.")}</div>`;
  card.onclick=e=>{if(e.target.closest("button"))card.close();};
  card.showModal();
  card.scrollTop=0;
}

function sceneName(v){
  if(v.tiles||v.chapter.fighting||v.chapter.trail?.foe)return "Battle";
  if(v.chapter.trail)return "Explore";
  if(v.phase!==0)return "Journey";
  return v.chapter.below?"Landing":siteNames[v.chapter.place];
}
function campaignMenu(v){
  const items=[
    ["talk","Conversation","Ask the DM or speak with "+v.nearby[0].resident],
    ["pack","Character","Equipment, skills, crafting and supplies"],
    ["realm","Settlements","Trade, recruit and manage relations"],
    ["party","Party & saves","Invite a player, restore a turn or share a world"]
  ];
  return '<div data-panel="menu"><section class="gameMenu">'+items.map(([id,title,hint])=>
    button("tab:"+id,"<b>"+title+"</b><span>"+escapeText(hint)+"</span>")).join("")+'</section></div>';
}
function questBook(v){
  const c=v.chapter, job=v.bag.quest||v.offer;
  const locked=v.phase!==0||c.fighting||c.trail||c.below;
  const routes={chapel:"Look for the missing names",ferry:"Speak with Iona",bridge:"Confront the collector",quay:"Return to the ferry district"};
  const paths=Object.entries(routes).filter(([k])=>c.options["story_"+k]).map(([k,hint])=>
    button("move:story_"+k,siteNames[k]+" · "+(k==="chapel"&&c.proof?"Inspect the bells":hint))).join("");
  const key=job&&String(job.dest+1);
  const actions=locked?[]:v.choices.filter(a=>["accept","resolve","abandon"].includes(a.key));
  const travel=v.bag.quest&&job.dest!==v.camp&&!locked&&!v.seat?
    (v.legal.includes(key)?button("move:"+key,"Travel to "+escapeText(v.towns[job.dest])+" · "+v.costs[job.dest]+" watches","primary"):button("roads","Find a route on the roads")):"";
  return `<div data-panel="quests" class="questBook">
    <section><small>${c.ending?"Chapter complete":"Main story"} · ${escapeText(c.campaign.title)}</small>
    <h2>${escapeText(c.ending?c.title:"Bring the twelve home")}</h2>
    <p>${escapeText(c.ending||c.text)}</p>
    ${c.proof?"<p>Signed manifest recovered</p>":""}
    ${!locked&&!c.ending&&!v.seat&&c.campaign.law==="Rising water"&&!c.flooded?"<p>Flood in "+(6-(c.tide||0))+" trips · up to −3 HP</p>":""}
    <div class="actions">${button("tab:field","Resume · "+sceneName(v),"primary")}${!locked?paths:""}</div>
    <details><summary>Story so far</summary>${c.log.map(line=>"<p>"+escapeText(line)+"</p>").join("")||escapeText(c.campaign.premise)}</details></section>
    ${job?`<section class="roadJob"><small>Road work · ${v.bag.quest?"Accepted":"Available"}</small><h2>${escapeText(job.title)}</h2>
    <p>${locked?"Resume your current encounter first. ": ""}${job.dest===v.camp?"At your destination":"Destination · "+escapeText(v.towns[job.dest])} · Reward 1 seal</p>
    <div class="actions">${travel}${actions.map(a=>button("move:"+a.key,escapeText(a.label))).join("")}</div></section>`:""}
    ${v.request?"<section><small>Local request</small>"+requestCard(v.request)+"</section>":""}</div>`;
}
function showTab(next,scroll=true,previous=null){
  tab=next;
  main.querySelectorAll("[data-panel]").forEach(p=>p.hidden=p.dataset.panel!==next);
  main.querySelectorAll(".dock button").forEach(b=>b.setAttribute("aria-pressed",String(b.dataset.op==="tab:"+(["field","quests"].includes(next)?next:"menu"))));
  if(scroll)window.scrollTo(0,0);
  mountField(state,previous);
}
function commands(v){
  if(v.tiles)return {A:"Left",D:"Right",W:"Up",S:"Down",X:"Strike",G:"Guard",E:"End turn",U:"Open gate",T:"Disarm",K:"Smash",L:"Shade"};
  if(v.phase===1)return {Q:"Ask about convoy",G:"Show ledger",F:"Fight",T:"Pay 10",L:"Stand aside"};
  if(v.panel===3)return {1:"Previous",2:"Next",3:"Equip / remove",4:"Rune",5:"Repair",6:"Sell",7:"Buy back",G:"Back"};
  if(v.panel===1)return {1:"Hero",2:"Inventory",3:"Explore",4:"Social",5:"Notices",G:"Back"};
  return {Y:"Assist"};
}
function realmPanel(v){
  const s=v.society;
  const m=v.market;
  const hire=v.staff.local;
  const labels={recruit:"Recruit · 1 ration",warden:"Train as warden",steward:"Train as steward",buy:`Buy · ${m.ask} silver`,sell:`Sell · ${m.bid} silver`,dawn:"Advance one day",mediate:"Mediate · 1 ration"};
  return `<div data-panel="realm">
    <section><small>Civilian day ${s.day} · ${s.peace?"Ceasefire · "+s.peace+" days":"Council"}</small>
    <h2>Relations</h2>${s.relations.map(r=>`<article>${r.pair} · <b>${r.status}</b></article>`).join("")}
    <p>The settlement clock leaves your adventure turns untouched.</p>
    <div class="actions">${v.worldActions.filter(k=>["dawn","mediate"].includes(k)).map(k=>button("move:"+k,labels[k])).join("")}</div></section>
    <section><small>${v.towns[v.camp]} · Market</small>
    <div class="stats"><div>Silver<b>${m.silver}</b></div><div>Rations<b>${v.bag.rations}</b></div><div>Town food<b>${m.food}</b></div></div>
    <p>${m.grain} grain · Merchant purse ${m.coins} · Ask ${m.ask} / bid ${m.bid}</p>
    <div class="actions">${v.worldActions.filter(k=>["buy","sell"].includes(k)).map(k=>button("move:"+k,labels[k])).join("")}</div></section>
    <section><small>Local service · ${v.towns[v.camp]}</small>
    <h2>${hire.name} · ${hire.rank}</h2>
    <p>${hire.role} · ${hire.xp} XP · ${hire.joined?"Under your command":"Recruit at trust 1 with one ration"}</p>
    <p>Wardens reduce threats. Stewards add provisions.</p>
    <div class="actions">${v.worldActions.filter(k=>["recruit","warden","steward"].includes(k)).map(k=>button("move:"+k,labels[k])).join("")}</div>
    <details><summary>Service history</summary>${[hire,...v.staff.alumni].map(p=>`<article>${p.name}<br>${p.log.join("<br>")}</article>`).join("")}</details>
    ${v.staff.command.map(p=>`<article>${p.town} · ${p.name} · ${p.rank}</article>`).join("")}</section>
    <section><small>Territories</small>${s.banners.map((b,i)=>`<article>${b}<br>${v.towns.filter((_,j)=>s.owners[j]===i).join(" · ")}</article>`).join("")}</section>
    <section><small>Recent events</small>${s.history.slice().reverse().map(h=>`<p>${h}</p>`).join("")||"<p>The council has yet to meet.</p>"}</section>
  </div>`;
}
function render(v,previous=null){
  useDistrict(v);
  const local=v.nearby[0],job=v.bag.quest||v.offer,pass=v.passport;
  const labels=commands(v);
  const action=k=>button("move:"+k,`<kbd>${k}</kbd> ${labels[k]||""}`);
  const moves=[...v.legal].map(action).join("")||(v.paired?"Waiting for the other seat.":"No further actions.");
  const battle=v.tiles;
  const orders=v.choices.map(c=>button("move:"+c.key,c.label)).join("");
  const report=v.civilians;
  const role=v.seat?"Guest":v.paired?"Lead + guest":"Solo";
  const title=battle?"The crossing":v.frontier?realms[v.region]:local.name;
  const intro=v.phase===0?"Choose a lit destination":v.phase===1?"The captain awaits your answer":"Field map";
  const people=v.council.map(a=>`<article><small>${a.name} · Bond ${a.bond}</small><p>${a.line}</p></article>`).join("");
  main.innerHTML=`<div class="mast"><small>${realms[v.region]}　/　Day ${v.day}　/　Turn ${v.version}</small>
    <h1>${title}</h1><div class="status">${v.hero} · ${role}　◇　${v.phase===0?v.watches+" watches":v.bag.rations+" rations"}</div></div>
    <div class="dock" role="group" aria-label="Campaign panels">
    ${button("tab:field",sceneName(v))}${button("tab:quests","Quests")}${button("tab:menu","Menu")}</div>
    ${campaignMenu(v)}
    <div data-panel="field" class="field">
    <dialog id="interaction" aria-label="Scene actions"></dialog>
    ${v.phase===0?`<div class="explore ${v.chapter.fighting?"fighting":v.chapter.place==="chapel"?"halls":""}">${v.chapter.trail?homestead(v,previous):(v.chapter.fighting?bridgeView(v):v.chapter.place==="chapel"?interior(v):fieldMap(v))+chapterPanel(v)}</div>
    <details class="roads" ${v.chapter.fighting||v.chapter.trail?.foe?"hidden":""}><summary>Regional roads · ${local.name} · ${v.watches} watches</summary>`:""}
    <div class="split"><section>
    ${battle?`<small>${["Lead","Ally","Foe"][v.turn]} acting · ${v.steps} steps</small>
      <div class="stats">${v.hp.map((hp,i)=>`<div>${["Lead","Ally","Foe"][i]}<b>${hp} HP</b></div>`).join("")}</div>`:`<small>${intro}</small>`}
    ${v.phase===0&&job?`<p class="objective">${v.bag.quest?"Underway":"Request"} · ${job.title} (${job.dest+1})</p>`:""}
    ${Object.keys(v.wildways).length?`<small>Wilderness crossings</small><div class="actions">${Object.entries(v.wildways).map(([k,r])=>button("move:"+k,escapeText(r.biome+" → "+r.name)+" · "+r.cost+" watches")).join("")}</div>`:""}
    ${battle?`<p class="battleHint">${v.legal.includes("X")?"In reach · tap Strike to attack.":v.steps?"Tap a marked tile to move. Get beside the enemy to strike.":"Choose an available action below."}</p>${nativeView(v)}`:v.phase===0?roadNetwork(v):`<div class="map">${v.nodes.map((n,i)=>
      `<span class="${v.position===i?"here":""}">${escapeText(n)}</span>`).join("")}</div>`}
    ${v.phase!==0?`<div class="actions">${moves}</div>`:button("tab:talk","Speak with "+local.resident+" →","primary")}
    ${battle&&!v.paired?`<article><small>Ally orders · ${v.bag.stance||"advance"}</small><div class="row">${orders}</div></article>`:""}
    </section><section id="journal"><small>Field notes</small></section></div>${v.phase===0?"</details>":""}</div>
    <div data-panel="talk" class="split">
    ${dmPanel(v)}
    ${planPanel()}
    <section class="dm"><label>Dungeon Master<select id="model">${v.models.map(m=>`<option ${m===selectedModel?"selected":""}>${m}</option>`).join("")}</select></label>
    <p>Offline stays local. Choosing a provider sends scene details when you ask.</p>
    ${button("tell","Narrate scene")}<p role="status" id="story"></p></section><section><small>${local.trade} · Trust ${local.trust}</small>
    ${face(local)}<p>“${escapeText(v.greeting)}”</p>${requestCard(v.request)}
    ${job?`<p class="objective">${v.bag.quest?"Underway":"Request"} · ${job.title} (${job.dest+1})</p>`:""}
    <div class="actions">${battle?button("tab:field","Return to battle"):orders||"No decisions available."}</div>
    ${local.history.slice(0,-1).map(h=>`<article>${h}</article>`).join("")}</section>
    <section><small>Companions</small>${companion(v.chapter)}${people}</section></div>
    <div data-panel="pack" class="split"><section>${portrait(v.hero,v.chapter)}${training(v.chapter.growth)}<small>Caravan supplies</small>
    <div class="stats"><div>Rations<b>${v.bag.rations}</b></div><div>Seals<b>${v.bag.seals||0}</b></div>
    <div>Ledger<b>${v.receipt?"Held":"Missing"}</b></div></div>
    <article><small>Road passport</small><p>${pass.credits}/12 lessons · Survival +${pass.survival} ${pass.banner?"⚑ Pathfinder":""}</p></article></section>
    <section>${equipment(v.chapter)}${smithy(v.chapter.forge)}<small>Frontier relics</small>
    ${v.frontier?`<p>${v.coins} coins · ${v.ore} ore</p>`:""}
    ${v.inventory.map((item,i)=>`<article class="${v.selected===i?"here":""}">${item}</article>`).join("")||"<p>No relics collected yet.</p>"}
    ${v.panel===3?`<div class="actions">${moves}</div>`:v.panel===1&&v.legal.includes("2")?button("move:2","Open inventory"):"<p>Manage relics through the frontier menu.</p>"}
    </section></div>
    ${questBook(v)}
    ${realmPanel(v)}
    <div data-panel="party">${shareWorld(v.chapter)}<section><small>Party & checkpoints</small>
    <p>${v.paired?`${v.visitor} · Visiting at level ${pass.level} ${v.seat?"(home "+v.home+")":""}`:"Solo expedition"}</p>
    <p>World ${v.id.slice(0,6)} · Saved at turn ${v.version}</p>
    ${v.paired?button("move:leave",v.seat?"Leave party":"Dismiss guest"):button("invite","Create invitation")}
    <div id="code"></div>${v.seat?"":`<div class="row">${input("target","Earlier turn number")}${button("restore","Restore solo")}</div>`}</section>
    <section><small>Nearby settlements</small>${v.nearby.map(r=>`<article>${r.name} · ${r.resident} · Trust ${r.trust}<br>${r.food} food · ${r.danger} threats · ${r.visits} visits</article>`).join("")}</section>
    <section><small>Settlement watch</small><p>${report?"Day "+report.day+" · "+report.report:"Optional · Let towns forage, patrol and train every hour while away."}</p>
    ${v.seat||v.chapter.trail?"":button("move:clock",report?.running?"Pause watch":"Start watch")}
    ${report?`<details><summary>Road reports · nearest first</summary>${report.towns.map(t=>`<p>${t.name} · ${t.food} food · ${t.danger} threats · ${t.trained} veterans</p>`).join("")}</details>`:""}</section></div>`;
  const journal=document.getElementById("journal");
  for(const line of [...v.lines.slice(v.phase===0?1:0),...(v.help?["Guest assistance ready."]:[])]){
    const p=document.createElement("p");p.textContent=line;journal.append(p);
  }
  if(battle)journal.insertAdjacentHTML("beforeend",people);
  placeRoads();
  positionTrail(v,previous);
  for(const f of main.querySelectorAll("[data-face]")){
    f.style.setProperty("--x",f.dataset.face%3*50+"%");
    f.style.setProperty("--y",Math.floor(f.dataset.face/3)*50+"%");
  }
  encounterControls(v);
  fillPlan();
  showDialogue(v);
  showTab(tab,false,previous);
}
async function read(id,version=-1){
  const v=await api("read",{id,version});
  if(!v)return;
  if(!state||state.id!==id||v.phase!==state.phase||(!state.chapter.fighting&&v.chapter.fighting)||(!state.chapter.trail?.foe&&v.chapter.trail?.foe)){tab="field";window.scrollTo(0,0);}
  if(canLink&&!plan)plan=await api("account");
  if(state&&v.id===state.id&&v.version!==state.version&&v.chapter.log.length<state.chapter.log.length)dialogue.delete(v.id);
  if(state&&(v.version!==state.version||v.id!==state.id))receipt="";
  const previous=state?.id===id&&state.version+1===v.version?state:null;
  state=v;
  watch();
  document.body.className="playing r"+v.region;
  nav.innerHTML=button("dimension",World3D.enabled()?"2D":"3D")+button("home","Campaigns");
  render(v,previous);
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
    if(cmd==="interact")inspectTarget(state,arg);
    if(cmd==="resident")document.querySelector("#resident").showModal();
    if(cmd==="inspect"){
      const episode=document.querySelector(".episode");
      if(state.chapter.place==="quay")episode.querySelector("details").open=true;
      episode.scrollIntoView({block:"start"});
    }
    if(cmd==="roads"){
      if(tab!=="field")showTab("field");
      const roads=document.querySelector(".roads");
      roads.open=true;
      roads.scrollIntoView({block:"center"});
    }
    if(cmd==="import")importWorld();
    if(cmd==="ask")await ask(arg);
    if(["link","models","unlink","probe","plan_scene"].includes(cmd))await planAction(cmd);
    if(cmd==="tab")showTab(arg);
    if(cmd==="dimension")await World3D.toggle();
    if(cmd==="tell"){
      selectedModel=value("model");
      const story=document.getElementById("story");
      story.textContent="Reading the scene…";
      const result=await api("narrate",{id:state.id,version:state.version,model:selectedModel});
      story.textContent=result.line+" · "+result.source;
    }
    if(cmd==="home")await lobby();
    if(cmd==="register")await lobby((await api(cmd)).key);
    if(cmd==="login"){await api(cmd,{key:value("key")});await lobby();}
    if(cmd==="logout"){await api(cmd);welcome();}
    if(cmd==="pick")pick(Number(arg));
    if(cmd==="open")await read(arg);
    if(cmd==="create"||cmd==="join"){
      const data=cmd==="create"?{name:value("hero"),...draftHero()}:{invite:value("invite"),home:value("home")};
      await read((await api(cmd,data)).id);
    }
    if(cmd==="invite"){
      const {invite}=await api(cmd,{id:state.id});
      document.getElementById("code").innerHTML=`<input readonly aria-label="Invitation" value="${invite}">`;
    }
    if(cmd==="poll")await read(state.id,state.version);
    if(cmd==="move"||cmd==="commit"||cmd==="restore"){
      const action=cmd==="restore"?"restore "+value("target"):arg;
      if(cmd==="restore"&&!confirm("Return to this checkpoint and dismiss any guest?"))return;
      await api("move",{id:state.id,version:state.version,action,nonce:crypto.randomUUID().replaceAll("-","")});
      if(tab==="quests"&&/^[1-9]$/.test(action))tab="field";
      if(tab!=="pack"&&!/^story_(pledge|releasejob|deliverjob)/.test(action)&&action.startsWith("story_"))tab="field";
      if(action==="leave"&&state.seat)await lobby();else await read(state.id);
      if(tab==="field"&&action==="resolve")note("Road work complete · +1 seal");
      if(tab==="field"&&action==="accept"&&state?.bag.quest)inspectTarget(state,"work");
      if(tab==="quests"&&["accept","resolve","abandon"].includes(action)){
        const book=document.querySelector(".questBook");
        (book?.querySelector(".roadJob")||book)?.scrollIntoView({block:"start"});
        note(action==="resolve"?"Road work complete · +1 seal":action==="accept"?"Road work accepted":"Road work abandoned");
      }
      if(/^[1-9]$/.test(action)&&tab==="field"&&state?.phase===0){
        window.scrollTo(0,0);
        if(cmd==="commit"&&state.choices.some(a=>a.key==="resolve"))inspectTarget(state,"work");
      }
      if(tab==="field"&&action.startsWith("story_")&&state){
        const c=state.chapter;
        if(cmd==="commit"&&state.phase===0&&!c.ending&&!c.fighting&&!c.trail&&["bridge","ferry"].includes(c.place)){
          window.scrollTo(0,0);
          inspectTarget(state,c.place);
        }else if(cmd==="commit"&&c.trail&&!c.trail.foe&&c.trail.at===c.trail.board.target&&action.startsWith("story_tile")){
          window.scrollTo(0,0);
          inspectTarget(state,"site");
        }else if(c.trail&&action.startsWith("story_tile")){
          const board=document.querySelector(".plot")?.getBoundingClientRect();
          if(board&&(board.top<45||board.bottom>innerHeight))document.querySelector(".plot").scrollIntoView({block:"center"});
        }else if(state.chapter.trail||action==="story_cross"||action==="story_backtrack"||state.chapter.place==="chapel"&&!state.chapter.ending){
          window.scrollTo(0,0);
        }else if(!state.chapter.fighting&&!sites[action.slice(6)]&&action!=="story_retreat"){
          document.querySelector(".episode")?.scrollIntoView({block:"start"});
        }else window.scrollTo(0,0);
      }
    }
  }catch(e){
    if(e instanceof Error && document.getElementById("planResult")){
      receipt=e.message;
      document.getElementById("planResult").textContent=receipt;
    }else if(e===401)welcome();
    else if(e===403&&state){state=null;await lobby();note("Party access ended.");}
    else if(e===409){await read(state.id);note("The turn changed. Choose again.");}
    else note(e===400?"Check the action or hero name (2–12 letters).":e===403?"Check your sign-in key or invitation.":"Connection interrupted. Retrying active games.");
  }finally{busy=false;}
}
document.addEventListener("click",e=>{const b=e.target.closest("button");if(b)run(b.dataset.op);});
document.addEventListener("keydown",e=>{
  if(document.querySelector("dialog[open]")||e.ctrlKey||e.altKey||e.metaKey||e.target.matches("input,select,textarea"))return;
  stepHero(e);
  if(e.repeat)return;
  const k=e.key.toUpperCase();
  if((tab==="field"||tab==="pack"&&state?.panel===3)&&k.length===1&&state?.legal.includes(k))run("move:"+k);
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
const canLink=document.querySelector('meta[name="account-link"]').content==="yes";
const usage='<a href="https://chatgpt.com/settings/usage" target="_blank" rel="noopener noreferrer">Manage usage</a>';
let plan=null, catalog=[], chosen="", receipt="";
function resetPlan(){
  plan=null;catalog=[];chosen="";receipt="";
}
function planPanel(){
  if(!canLink)return '<p>ChatGPT linking requires the local Android or desktop launcher.</p>';
  return `<section class="dm"><small>Personal connection</small><h2>ChatGPT</h2>
    <p id="identity"></p>
    ${plan?.linked?`<div class="row">${button("models","Refresh models")}${button("link","Reconnect")}${button("unlink","Disconnect")}</div>
    <p>Using ChatGPT plan · ${usage}</p>
    <label>Account models<select id="catalog"></select></label>
    <p>Each button below sends one request using your plan or credits. Test sends a short prompt. Narrate sends scene details, memories and candidate lines.</p>
    <div class="actions">${button("probe","Test selected model","primary")}${button("plan_scene","Narrate with ChatGPT")}</div>`:
    `<p>Connect an eligible account to use your ChatGPT plan or credits. Only this game account can request narration with it. Keep your game key private.</p>
    ${button("link","Continue with ChatGPT","primary")}`}
    <p role="status" id="planResult"></p></section>`;
}
function fillPlan(){
  const box=document.getElementById("identity");
  if(!box)return;
  box.textContent=plan?.label||"";
  const result=document.getElementById("planResult");
  result.textContent=receipt;
  const select=document.getElementById("catalog");
  if(!select)return;
  select.add(new Option("Choose a model",""));
  for(const m of catalog)select.add(new Option(m.name,m.slug));
  select.value=chosen;
  select.onchange=()=>{chosen=select.value;result.textContent="";receipt="";};
}
async function planCall(op,payload={}){
  const r=await api(op,payload);
  if(r.problem)throw new Error(r.problem);
  return r;
}
async function planAction(cmd){
  if(cmd==="link"){
    const r=await planCall("link");
    sessionStorage.setItem("returnWorld",state.id);
    location.assign(r.url);
    return;
  }
  if(cmd==="unlink"){
    const r=await planCall("unlink");
    resetPlan();
    receipt=r.revoked?"Disconnected.":"Removed locally. Confirm revocation in ChatGPT Settings.";
  }else if(cmd==="models"){
    chosen="";catalog=[];
    catalog=(await planCall("models")).models;
    receipt=catalog.length?"Select a model from your account.":"No eligible models returned.";
  }else{
    const m=catalog.find(m=>m.slug===chosen);
    if(!m){note("Refresh models and choose one first.");return;}
    document.getElementById("planResult").textContent="Waiting for ChatGPT…";
    const r=await planCall(cmd,{slug:chosen,id:state.id,version:state.version});
    receipt=`${r.line} · Requested ${chosen} · Returned ${r.model}`;
  }
  render(state);
}
async function start(){
  if(location.pathname!=="/auth/callback")return run("home");
  const q=new URLSearchParams(location.search);
  history.replaceState(null,"","/");
  const world=sessionStorage.getItem("returnWorld");
  sessionStorage.removeItem("returnWorld");
  let message;
  try{
    const r=await planCall("finish",{code:q.get("code"),state:q.get("state"),client_id:q.get("client_id"),error:q.get("error")});
    if(r.first)alert("You’re using your ChatGPT plan. Eligible requests use your plan or credits. Manage usage in ChatGPT Settings.");
    message="Connected. Refresh models to check Astra availability.";
  }catch(e){message=e.message||"Sign-in failed. Return to the same browser and reconnect.";}
  if(world){
    await run("open:"+world);
    if(state){showTab("talk");receipt=message;fillPlan();return;}
  }
  await run("home");note(message);
}
start();

function equipment(c){
  const glyph={blade:"M6 23L20 9L28 4L23 13L9 26ZM4 18L14 28M8 24L3 29",
    shield:"M16 3L28 8Q28 24 16 29Q4 24 4 8ZM16 4V28M6 13H26",
    tonic:"M11 3H21V7H19V12A9 9 0 1 1 13 12V7H11ZM8 19H24"};
  return `<small>Expedition kit · ${c.hp} HP</small><p>One hand free for gear. Changes lock in battle.</p>
    ${c.gear.map(i=>`<article class="kit ${i.worn?"here":""}">
    <svg viewBox="0 0 32 32" aria-hidden="true"><path d="${glyph[i.key]||glyph.blade}"/></svg>
    <div><b>${i.name}${i.worn?" · Equipped":i.key==="tonic"?" × "+i.count:""}</b><p>${i.effect}</p></div>
    ${i.action?button("move:story_"+i.action,i.worn?"Stow":i.key==="tonic"?"Drink":"Equip"):""}</article>`).join("")}`;
}

function training(g){
  return `<article><small>Expedition level ${g.level} · ${g.xp} XP</small>
    <h2>${g.points} talent points</h2>
    <p>Find supplies, help Iona and defeat keepers. Earn a point every 100 XP up to level 5. Training outside your class commits your second class.</p>
    ${g.tracks.map(path=>`<h3>${path.name}${path.active?" ◆":""}</h3>
    <div class="actions">${path.nodes.map(n=>n.buy?button("move:story_"+n.key,n.label):`<p>${n.known?"✓":"◇"} ${n.label}</p>`).join("")}</div>`).join("")}</article>`;
}

function smithy(f){
  return `<article><small>Camp forge · ${f.left} shards</small><h2>${f.rank} reed knife</h2>
  <p>Cache +1 · Hunter +1 · Watchman +2 · Regent +3</p>
  ${f.rank==="Epic"?"<p>Fully forged</p>":"<p>Temper for one shard. Spend two more on one permanent finish.</p>"}
  <div class="actions">${Object.entries(f.recipes).map(([k,s])=>button("move:story_"+k,s)).join("")}</div></article>`;
}

function requestCard(job){
  if(!job)return "";
  return `<article class="commission"><small>${job.active?"Promised to":"Request from"} ${escapeText(job.patron)} · ${escapeText(job.town)}</small>
    <p>“${escapeText(job.reason)}”</p><b>${escapeText(job.goal)}</b>
    <p>Return to ${escapeText(job.town)} · 100 XP · 1 shard · 1 trust</p>
    <div class="actions">${Object.entries(job.actions).map(([k,s])=>button("move:story_"+k,s)).join("")}</div></article>`;
}
