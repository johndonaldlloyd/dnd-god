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
