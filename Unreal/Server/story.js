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
  return {choices:[region,...values.slice(0,5)],draft:{vow:values[5],trait:values[6]}};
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
  const choices=Object.entries(c.options).map(([k,label])=>button("move:"+k,escapeText(label))).join("");
  return `<section class="episode"><div class="panorama ${c.place}" role="img" aria-label="${escapeText(c.title)}"><div></div></div><div class="prose"><small>The last fare · ${c.ending?"Epilogue":"River district"}</small>
  <h2>${escapeText(c.title)}</h2><p>${escapeText(c.text)}</p>
  ${c.log.length?`<blockquote>${escapeText(c.log.at(-1))}</blockquote>`:""}
  ${companion(c)}<div class="actions">${choices}${button("tab:talk","Ask the DM")}</div>
  ${c.proof?"<p>◇ Signed manifest</p>":""}
  <details><summary>Travel journal</summary>${c.log.map(s=>`<p>${escapeText(s)}</p>`).join("")}</details>
  </div></section>`;
}
function companion(c){
  if(!c.bond)return "";
  return `<article><small>Iona · Bond ${c.bond} · ${c.joined?"Ferryman in party":c.bond<0?"Estranged":"Listening"}</small>
  <p>${c.ending?c.bond>0?"She keeps a place for you by the stove.":"The ferry house is closed.":c.bond<0?"She remembers the threat.":c.confided?"Safety line secured.":c.joined?"“Find the ledger before we go after him.”":"“Will you help me find my brother?”"}</p></article>`;
}
