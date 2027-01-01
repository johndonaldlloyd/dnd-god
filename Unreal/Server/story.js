"use strict";
const dialogue=new Map();
function escapeText(value){
  const el=document.createElement("span");
  el.textContent=value;
  return el.innerHTML;
}
function dmPanel(v){
  return `<section class="dm"><small>At the table · ${v.hero}</small>
  <div id="exchange" aria-live="polite"></div>
  <label>What do you say or try?<textarea id="intent" maxlength="480" placeholder="I offer to share food. What might it cost us?"></textarea></label>
  <div class="row">${button("ask:local","Local hint")}${plan?.linked?button("ask:live","Ask ChatGPT","primary"):""}</div>
  <p>${plan?.linked?"Choose a model below. Ask sends the scene, campaign, question and last two exchanges using your plan. ":"Link below for free-form dialogue. "}Local hints match keywords. Only confirmed moves change the world.</p></section>`;
}
function showDialogue(v){
  const box=document.getElementById("exchange");
  for(const entry of dialogue.get(v.id)||[]){
    const a=document.createElement("article");
    a.textContent=entry.text;
    box.append(a);
    if(entry.key&&entry.version===v.version){
      const label=v.choices.find(c=>c.key===entry.key)?.label||v.chapter?.options[entry.key]||v.towns[Number(entry.key)-1];
      if(label)a.insertAdjacentHTML("beforeend",button("move:"+entry.key,"Confirm · "+escapeText(label)));
    }
  }
}
async function ask(kind){
  const question=value("intent"),live=kind==="live";
  if(!question)return note("Enter a question or an action first.");
  if(live&&!chosen)return note("Refresh models and select your model below.");
  const {id,version}=state;
  const lines=dialogue.get(id)||[];
  note("Listening…");
  const result=await api("ask",{id,version,question,slug:live?chosen:null,history:lines.slice(-4).map(x=>x.text.slice(0,360))});
  if(result.problem)return note(result.problem);
  lines.push({text:"You · "+question},{text:(result.model||"Local")+" · "+result.reply,key:result.key,version});
  dialogue.set(id,lines.slice(-6));
  note("");
  render(state);
  document.querySelector("#exchange article:last-child").scrollIntoView({block:"center"});
}
const vows=["Shelter the stranded","Expose the toll ring","Bring the missing home"];
const traits=["Patient","Defiant","Watchful"];
function draftHero(){
  const values=Array.from(main.querySelectorAll("#sheet select"),e=>Number(e.value));
  return {choices:[region,...values.slice(0,5)],draft:{vow:values[5],trait:values[6],...worldDraft()}};
}
function portrait(name,c){
  return `<div class="portrait kin${c.kin} dye${c.dye}"><div class="figure"></div><div>
  <small>${c.trait} · ${["Vanguard","Scout","Warden"][c.role]}</small>
  <h2>${escapeText(name)}</h2><p>${escapeText(c.vow)}</p>
  <small>${["14 bridge HP","Quick shot","Healing ward"][c.role]}</small></div></div>`;
}
function preview(){
  const {choices:[,role,kin,,dye],draft}=draftHero();
  document.getElementById("preview").innerHTML=portrait(value("hero")||"Unnamed",{role,kin,dye,trait:traits[draft.trait],vow:vows[draft.vow]});
}
function chapterPanel(v){
  const c=v.chapter;
  const world=c.campaign;
  if(c.fighting){
    const moves=Object.entries(c.options).filter(([k])=>!["story_left","story_right"].includes(k));
    const buttons=moves.sort(([a],[b])=>Number(a==="story_retreat")-Number(b==="story_retreat")).map(([k,label])=>
      button("move:"+k,escapeText(label),k==="story_retreat"?"withdraw":"")).join("");
    return `<section class="episode"><div class="prose combatBar">
      <small>${v.seat?"Guest support":"Your move · "+c.charges+" skill uses"}</small>
      <p>${v.seat?(buttons?"Distract the collector before your ally acts.":"Waiting for the party leader."):"Move one lane or act below. The collector then attacks. Zero HP can kill you."}</p>
      <div class="actions">${buttons}</div>
      <div role="status">${escapeText(c.log.at(-1)||"")}</div></div></section>`;
  }
  const choices=Object.entries(c.options).filter(([k])=>k!=="story_explore"&&!(c.place==="chapel"&&anchors[k.slice(6)])&&!(k.slice(6) in sites)&&!["story_left","story_right"].includes(k)).map(([k,label])=>button("move:"+k,escapeText(label))).join("");
  return `<section class="episode"><div class="panorama ${c.place}" role="img" aria-label="${escapeText(c.title)}"><div></div></div><div class="prose"><small>${escapeText(world.title)} · ${c.ending?"Epilogue":world.tone}</small>
  ${c.fighting?"":button("tab:field","Back to map","backMap")}<h2>${escapeText(c.title)}</h2>${!c.log.length?`<p>${escapeText(world.premise)}</p>`:""}<p>${escapeText(c.text)}</p>
  ${c.ending&&!c.dead?`<p>Vow ${c.fulfilled?"kept":"unfulfilled"} · ${escapeText(c.vow)}</p>`:""}
  ${world.law==="Rising water"&&!c.flooded&&!c.ending?`<small>Flood in ${6-(c.tide||0)} journeys · lose up to 3 HP</small>`:""}
  ${c.log.length&&c.log.at(-1)!==c.title&&c.log.at(-1)!==c.ending?`<blockquote>${escapeText(c.log.at(-1))}</blockquote>`:""}
  ${companion(c)}<div class="actions">${choices}${button("tab:talk","Ask the DM")}</div>
  ${c.ledger?"<p>◇ Payoff ledger</p>":""}
  ${c.proof?"<p>◇ Signed manifest</p>":""}
  <details><summary>Travel journal</summary><p>${escapeText(world.mystery)}</p><p>${world.law} · ${escapeText(c.vow)}</p>${c.log.map(s=>`<p>${escapeText(s)}</p>`).join("")}</details>
  </div></section>`;
}
function companion(c){
  if(!c.bond)return "";
  return `<article><small>Iona · Bond ${c.bond} · ${c.joined?"Ferryman in party":c.bond<0?"Estranged":"Listening"}</small>
  <p>${c.dead?"The bridge falls quiet.":c.ending?c.bond>0?"She keeps a place for you by the stove.":"The ferry house is closed.":c.bond<0?"She remembers the threat.":c.rescued?"The safety line has snapped.":c.confided?"Safety line secured.":c.joined?"“Find the ledger before we go after him.”":"“Will you help me find my brother?”"}</p></article>`;
}
const tones=["Heroic","Uneasy","Dread"], laws=["Sanctuary","Blood toll","Rising water"];
function sessionZero(){
  return `<details id="session"><summary>Session zero · Make this world yours</summary>
  <p>Choose a starting region above. Keep its story or write your own premise for the DM. All worlds start with the river mystery and share the same road map rules. Your party can see these details.</p>
  <label>Campaign title<input id="title" maxlength="48"></label>
  <label>What happened here?<textarea id="premise" maxlength="400"></textarea></label>
  <label>Unanswered question<input id="mystery" maxlength="160" placeholder="Who paid for the missing twelve?"></label>
  <div class="row"><label>Story tone<select id="tone">${tones.map(t=>`<option>${t}</option>`).join("")}</select></label>
  <label>World rule<select id="law"><option>Sanctuary · chapel blessing</option><option>Blood toll · enemy +3 HP</option><option>Rising water · flood in 6 trips</option></select></label></div>
  <details><summary>Start from a friend's world</summary>
  <label>Paste campaign code<textarea id="seed" maxlength="5000"></textarea></label>${button("import","Load settings")}</details></details>`;
}
function pitch(i){
  document.getElementById("title").placeholder=["Bells of Highvale","The Ember Toll","Salt and Silence"][i];
  document.getElementById("premise").placeholder=hooks[i];
  for(const field of ["tone","law"])document.getElementById(field).selectedIndex=i;
}
function worldDraft(){
  return {title:value("title"),premise:value("premise"),mystery:value("mystery"),
    tone:document.getElementById("tone").selectedIndex,law:document.getElementById("law").selectedIndex};
}
function shareWorld(c){
  const w=c.campaign;
  const code=JSON.stringify({format:1,region:c.region,...w,tone:tones.indexOf(w.tone),law:laws.indexOf(w.law)});
  return `<details><summary>Share campaign settings</summary>
  <p>Copy this into Session zero to start a separate game. Includes your premise and mystery. Excludes players, progress and keys.</p>
  <textarea aria-label="Campaign code" readonly>${escapeText(code)}</textarea></details>`;
}
function importWorld(){
  try{
    const data=JSON.parse(value("seed"));
    const fields=["title","premise","mystery"];
    if(data.format!==1||![data.region,data.tone,data.law].every(i=>Number.isInteger(i)&&i>=0&&i<3)||
       fields.some(k=>typeof data[k]!=="string"||data[k].length>document.getElementById(k).maxLength))throw Error();
    pick(data.region);
    for(const k of fields)document.getElementById(k).value=data[k];
    for(const k of ["tone","law"])document.getElementById(k).selectedIndex=data[k];
    note("World loaded. Review your settings and hero.");
  }catch{note("Invalid campaign code. Check the entire text was copied.");}
}
