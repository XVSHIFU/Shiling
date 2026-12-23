(()=>{
  Shiling.grantFrames(document.body);
  const get=<T extends HTMLElement=HTMLElement>(sel:string)=>document.querySelector<T>(sel)!;
  const input=(key:string)=>get<HTMLInputElement>("#"+key);
  const el=<K extends keyof HTMLElementTagNameMap>(kind:K,value="")=>{
    const node=document.createElement(kind);node.textContent=value;return node;
  };
  const screenDark=matchMedia("(prefers-color-scheme: dark)");
  const reduced=matchMedia("(prefers-reduced-motion: reduce)");
  const sample=new Shiling.Actor();
  const sampleBox=get("#sample"),demo=get("#buddyPreview");
  let pet=Shiling.buddy(null),sampleTimer=0;
  sampleBox.append(sample.canvas);
  const select=<T extends string>(id:T)=>get<HTMLSelectElement>("#"+id);
  for(const n of Shiling.buddySizes)select("petSize").add(new Option(Math.round(n*100/124)+"%",String(n)));
  for(const n of Shiling.bubbleSizes)select("petFont").add(new Option(String(n),String(n)));
  for(const name of ["日常","表情","玩耍","工作","节令","进食","表演"]){
    const group=el("optgroup");group.label=name;
    for(const entry of ShilingPet.frames)if(entry.group===name)group.append(new Option(entry.label,entry.key));
    select("petAct").append(group);
  }
  function sampleAction(key:string){
    clearInterval(sampleTimer);
    if(demo.hidden){sample.clear();return;}
    const c=ShilingPet.frames.find(f=>f.key===key)??ShilingPet.frames[0];
    const width=Math.min(pet.size,122*ShilingPet.width/c.h,136*ShilingPet.width/c.w);
    sampleBox.style.width=width*c.w/ShilingPet.width+"px";
    sampleBox.style.height=width*c.h/ShilingPet.width+"px";
    const draw=()=>sample.draw(width,!reduced.matches&&prefs.fps>0);
    sample.load(c,width,draw);
    if(!reduced.matches&&prefs.fps)sampleTimer=window.setInterval(draw,Math.round(1000/ShilingPet.rate));
  }
  function refreshBuddy(){
    input("petOn").checked=pet.enabled;
    input("petVoice").checked=pet.voice;input("petRoam").checked=pet.roam;
    get("#petSleep").textContent=pet.sleep?"叫醒":"休息";
    select("petSize").value=String(pet.size);select("petFont").value=String(pet.font);
    select("petSide").value=pet.side<50?"19":"81";
    get("#hello").style.fontSize=pet.font+"px";
    get("#hello").textContent=pet.sleep?"晚安。":"我在这儿，慢慢来。";
    demo.style.backgroundImage="url(view"+(screenDark.matches?7:3)+".jpg)";
    get("#chatState").textContent=pairing?offline?"桌面连接异常":"已连接时令":"对话需要连接桌面";
    get("#chat").textContent=pairing?"打开对话":"去连接";
    get("#useStyle").hidden=!pairing;
    sampleAction(pet.sleep?"sleep":"idle");
  }
  function saveBuddy(){
    pet=Shiling.buddy(pet);refreshBuddy();
    chrome.storage.local.set({buddy:pet}).catch(()=>toast("伙伴设置没有保存"));
  }
  input("petOn").onchange=()=>{pet.enabled=input("petOn").checked;saveBuddy();};
  input("petVoice").onchange=()=>{pet.voice=input("petVoice").checked;saveBuddy();};
  input("petRoam").onchange=()=>{pet.roam=input("petRoam").checked;saveBuddy();};
  select("petFont").onchange=()=>{pet.font=Number(select("petFont").value);saveBuddy();};
  select("petSize").onchange=()=>{pet.size=Number(select("petSize").value);saveBuddy();};
  select("petSide").onchange=()=>{pet.side=Number(select("petSide").value);saveBuddy();};
  get("#petSleep").onclick=()=>{pet.sleep=!pet.sleep;saveBuddy();};
  get("#tryAct").onclick=()=>sampleAction(select("petAct").value);
  get("#useStyle").onclick=async()=>{
    const help=get("#buddyHelp");
    try{
      const r=await chrome.runtime.sendMessage({type:"garden",action:"style"});
      if(!r?.style){help.textContent=r?.error||"请确认桌面连接正常。";return;}
      Object.assign(pet,r.style);saveBuddy();
      help.textContent="已套用桌面小鲸的大小、字号与左右位置，之后仍可单独调整。";
    }catch{help.textContent="请检查桌面连接后再试。";}
  };
  select("petAct").onchange=()=>sampleAction(select("petAct").value);
  get("#chat").onclick=async()=>{
    if(!pairing){get("[data-tab=life]").click();get("#link").focus();return;}
    try{
      const r=await chrome.runtime.sendMessage({type:"garden",action:"chat"});
      if(!r?.opened)get("#buddyHelp").textContent=r?.error||"请先启动时令。";
      else window.close();
    }catch{get("#buddyHelp").textContent="请检查桌面连接后再试。";}
  };
  const paint=new Shiling.Painter(get("canvas"));
  const sites=Shiling.sites, catalog=ShilingCatalog.themes;
  let prefs:UserPrefs=Shiling.normalize(null),timer=0;
  let selectedSites:string[]=[];
  function toast(str:string){
    const info=get("#info");info.textContent=str;info.hidden=false;clearTimeout(timer);
    timer=window.setTimeout(()=>info.hidden=true,2700);
  }
  function options(node:HTMLSelectElement,site=false){
    node.add(new Option(site?"全局主题":"跟随节气",site?"":"auto"));
    for(const [label,from,to] of [["常用",24,29],["节气",0,24],["节日",29,41]] as const){
      const group=el("optgroup");group.label=label;
      for(const t of catalog.slice(from,to))group.append(new Option(t.name,t.key));
      node.append(group);
    }
  }
  const theme=get<HTMLSelectElement>("#theme");options(theme);
  const gardenOption=new Option("窗沿牧场","pasture");gardenOption.disabled=true;theme.add(gardenOption,0);
  theme.onchange=()=>{if(theme.value!=="pasture"){prefs.theme=theme.value;prefs.pasture=false;save();}};
  const crop=get<HTMLSelectElement>("#crop"),prop=get<HTMLSelectElement>("#prop");
  let pairing=false,updating=false,offline=false,pendingSeed=-1;
  let localPlot=Shiling.plot(prefs)!,linkError="";
  async function remote(action:string){
    const result=await chrome.runtime.sendMessage({type:"garden",action});
    const plot=Shiling.plot(result?.plot);
    if(!plot){linkError=typeof result?.error==="string"?result.error:"无法连接，请检查时令与扩展版本。";throw Error(linkError);}
    linkError="";
    Object.assign(prefs,plot);offline=false;
  }
  function pasture(on:boolean){
    prefs.pasture=on;
    if(on&&!prefs.planted)prefs.planted=Date.now();
  }
  async function edit(action:string,local:()=>void,after:()=>void=()=>{}){
    if(updating)return;
    updating=true;
    try{
      if(pairing){redraw();await remote(action);}else local();
      after();save();
    }catch{offline=true;toast("桌面连接不可用，未更改牧场");}
    finally{updating=false;redraw();}
  }
  get("#copyId").onclick=async()=>{
    try{await navigator.clipboard.writeText(chrome.runtime.id);toast("已复制 ID，请粘贴到桌面端的「窗沿牧场」");}
    catch{get("#linkHelp").textContent="请复制此扩展 ID  "+chrome.runtime.id;}
  };
  get("#link").onclick=async()=>{
    if(updating)return;
    updating=true;
    try{
      linkError="";
      if(pairing){
        const r=await chrome.runtime.sendMessage({type:"garden",action:"disconnect"});
        if(!r?.disconnected)throw Error();
        Object.assign(prefs,localPlot);pairing=false;offline=false;pendingSeed=-1;
        if(!prefs.planted)prefs.pasture=false;
        save();toast("已切回网页原来的田，桌面作物保留");
      }else{
        if(!await chrome.permissions.request({permissions:["nativeMessaging"]})){
          linkError="浏览器未授权本机通信。网页牧场仍可独立使用。";return;
        }
        localPlot=Shiling.plot(prefs)!;
        await remote("connect");pairing=true;pendingSeed=-1;
        if(!prefs.planted)prefs.pasture=false;
        save();toast("已连接，桌面和网页可分别开关显示");
      }
    }catch{
      if(!pairing)await chrome.permissions.remove({permissions:["nativeMessaging"]}).catch(()=>{});
      if(!linkError)linkError=pairing?"未能断开，请重新打开扩展。":"请检查浏览器的本机通信权限，再重试。";
    }finally{updating=false;redraw();}
  };
  input("visitors").onchange=()=>{prefs.visitors=input("visitors").checked;save();};
  input("pasture").onchange=()=>{
    const on=input("pasture").checked;
    if(on&&!prefs.planted&&pairing)void edit("begin",()=>{},()=>pasture(true));
    else{pasture(on);save();}
  };
  input("reverse").onchange=()=>{
    const right=input("reverse").checked;
    void edit(right?"right":"left",()=>prefs.reverse=right);
  };
  prop.onchange=()=>{
    const i=prop.selectedIndex;
    void edit("prop"+i,()=>prefs.prop=i);
  };
  crop.onchange=()=>pendingSeed=crop.selectedIndex;
  get("#plant").onclick=()=>{
    const i=crop.selectedIndex;
    void edit("seed"+i,()=>{prefs.planted=Date.now();prefs.crop=i;},()=>{
      pendingSeed=-1;pasture(true);toast("种下了"+crop.options[i].text);
    });
  };
  get("#feed").onclick=()=>void edit("feed",()=>prefs.fed=Date.now(),()=>toast("给小兔放了一根胡萝卜"));
  get("#replay").onclick=()=>paint.replay();
  input("power").onchange=()=>{prefs.paused=!input("power").checked;save();};
  for(const [i,site] of sites.entries()){
    const row=el("div");row.className="row site";
    const label=el("label");label.htmlFor=site.id;
    const dot=el("i");dot.style.setProperty("--site",["#158570","#5482d1","#cf724a","#4568e9"][i]);
    label.append(dot,site.name);
    const select=el("select");options(select,true);
    select.id="theme-"+site.id;select.setAttribute("aria-label",site.name+" 主题");
    select.onchange=()=>{prefs.overrides[site.id]=select.value;save();};
    const sw=el("input");sw.type="checkbox";sw.setAttribute("role","switch");sw.id=site.id;sw.disabled=true;
    sw.onchange=async()=>{
      const enable=sw.checked;
      try{
        sw.disabled=true;
        const origin={origins:[Shiling.origin(site.domain)]};
        if(enable){
          if(!await chrome.permissions.request(origin))toast("未获得授权，保留原设置");
        }else await chrome.permissions.remove(origin);
        await checkSites();
      }catch{toast("授权未生效，请检查扩展的网站访问权限");}
      finally{redraw();}
    };
    row.append(label,select,sw);get("#list").append(row);
  }
  const sliders=[["density","密度",0,200],["speed","速度",20,200],["level","强度",0,180],["opacity","不透明",20,100]] as const;
  for(const [k,label,lo,hi] of sliders){
    const row=el("div");row.className="row slider";
    const text=el("label",label);text.htmlFor=k;
    const bar=el("input");bar.type="range";bar.min=String(lo);bar.max=String(hi);bar.step="5";bar.id=k;
    const value=el("span");value.id="v-"+k;
    bar.oninput=()=>{prefs[k]=Number(bar.value);value.textContent=prefs[k]+"%";updatePreview();};
    bar.onchange=save;
    row.append(text,bar,value);get("#parameters").append(row);
  }
  const bools=["interactive","corners","holidays"] as const;
  for(const k of bools)input(k).onchange=()=>{prefs[k]=input(k).checked;save();};
  input("color").onchange=()=>{prefs.color=input("color").value.slice(1);save();};
  get("#resetColor").onclick=()=>{prefs.color="";save();};
  input("fps").onchange=()=>{prefs.fps=Number(input("fps").value);save();};
  function updatePreview(){
    const t=catalog[Shiling.index(prefs)];
    const scene=t.i<24?Math.floor(t.i/6):[0,1,2,3,1,3,0,0,0,1,1,2,2,2,3,0,3][t.i-24];
    const bg=t.kind==="moon"&&!prefs.pasture?(screenDark.matches?9:8):scene+(screenDark.matches?4:0);
    get(".scene").style.backgroundImage="url(view"+bg+".jpg)";
    get("#name").textContent=prefs.pasture?"窗沿牧场":t.name;get("#season").textContent=t.group;
    paint.size(288,37,15);paint.configure(prefs);paint.show(!prefs.paused&&demo.hidden);
  }
  function redraw(){
    if(!demo.hidden)refreshBuddy();
    input("visitors").checked=prefs.visitors;
    input("visitors").disabled=prefs.pasture;
    input("reverse").checked=prefs.reverse;
    input("pasture").checked=prefs.pasture;
    get<HTMLButtonElement>("#feed").disabled=updating||!prefs.pasture;
    for(const id of ["#plant","#link","#prop","#reverse","#crop","#pasture"])get<HTMLInputElement>(id).disabled=updating;
    get("#plant").textContent=prefs.planted?"重新播种":"播种";
    get("#copyId").hidden=pairing;get("#link").textContent=pairing?"断开":"连接";
    get("#linkLabel").textContent=pairing?(offline?"桌面暂时离线":"已共享桌面牧场"):"共享桌面牧场";
    get("#linkHelp").classList.toggle("warning",!!linkError);
    get("#linkHelp").textContent=linkError?linkError:pairing?
      (offline?"暂时显示上次的进度。检查桌面端的连接后重试。":"使用桌面的田，显示开关各自独立。断开后恢复原来的网页牧场。"):
      "在桌面端「窗沿牧场」里允许此 ID，再点连接。网页原来的田会保留。";
    get<HTMLButtonElement>("#replay").disabled=prefs.paused||!prefs.fps||reduced.matches||!Shiling.hasStory(prefs);
    crop.selectedIndex=pendingSeed<0?prefs.crop:pendingSeed;prop.selectedIndex=prefs.prop;
    const age=Math.max(0,Date.now()-prefs.planted)/3600000;
    get("#grow").textContent=!prefs.planted?"播种后自行生长，四个网站共用这块地。":
      crop.options[prefs.crop].text+" · "+(age<.5?"刚播种":age<6?"已发芽":age<24?"生长中":prefs.crop===2?"开花了":"成熟了")+
      "。重新播种会替换这块地的作物。";
    gardenOption.hidden=!prefs.pasture;theme.value=prefs.pasture?"pasture":prefs.theme;input("power").checked=!prefs.paused;
    for(const site of sites){
      const enabled=selectedSites.includes(site.id);
      input(site.id).checked=enabled;input(site.id).disabled=false;
      const select=get<HTMLSelectElement>("#theme-"+site.id);
      select.disabled=!enabled;select.value=prefs.overrides[site.id]||"";
    }
    input("fps").value=String(prefs.fps);
    for(const [k] of sliders){input(k).value=String(prefs[k]);get("#v-"+k).textContent=prefs[k]+"%";}
    input("color").value="#"+(prefs.color||catalog[Shiling.index(prefs)].ink);
    for(const k of bools)input(k).checked=prefs[k];
    get("#reduced").hidden=!reduced.matches;
    updatePreview();
  }
  function save(){
    redraw();
    const saved=pairing?{...prefs,...localPlot}:prefs;
    chrome.storage.local.set({prefs:saved}).catch(()=>toast("设置保存失败"));
  }
  async function checkSites(){
    const result=await chrome.runtime.sendMessage({type:"sites"});
    if(!Array.isArray(result?.allowed))throw Error("无站点记录");
    selectedSites=result.allowed;
  }
  for(const b of document.querySelectorAll<HTMLButtonElement>("[data-tab]")){
    b.onclick=()=>{
      for(const item of document.querySelectorAll<HTMLButtonElement>("[data-tab]")){
        item.setAttribute("aria-pressed",String(item===b));get("#"+item.dataset.tab).hidden=item!==b;
      }
      demo.hidden=b.dataset.tab!=="buddy";get(".scene").hidden=!demo.hidden;
      refreshBuddy();updatePreview();
    };
  }
  get(".scene").onpointermove=e=>{
    const bounds=get(".example").getBoundingClientRect();
    paint.pointer(e.clientX-bounds.left,e.clientY-bounds.top);
  };
  get(".scene").onpointerleave=()=>paint.pointer(-500,-500);
  get("#reset").onclick=()=>{
    prefs={...prefs,...Shiling.visual(Shiling.defaults),fps:30,holidays:true,visitors:true,pasture:false};save();toast("已恢复默认值，保留网站选择和种植进度");
  };
  get("#import").onclick=()=>input("file").click();
  input("file").onchange=async()=>{
    const file=input("file").files?.[0];input("file").value="";
    if(!file)return;
    try{
      if(file.size>8192)throw Error();
      Object.assign(prefs,Shiling.readPreset(JSON.parse(await file.text())));prefs.pasture=false;save();toast("已应用主题");
    }catch{toast("请选择有效的时令主题文件");}
  };
  get("#export").onclick=()=>{
    const preset=Shiling.preset(prefs);
    const url=URL.createObjectURL(new Blob([JSON.stringify(preset)],{type:"application/json"}));
    const link=el("a");link.href=url;link.download="时令 · "+preset.name+".json";link.click();
    setTimeout(()=>URL.revokeObjectURL(url),5000);
  };
  screenDark.onchange=redraw;reduced.onchange=redraw;
  window.addEventListener("pagehide",()=>{clearInterval(sampleTimer);sample.clear();paint.dispose();});
  Promise.all([chrome.storage.local.get(["prefs","sharedPlot","buddy"]),checkSites()]).then(async ([data])=>{
    pet=Shiling.buddy(data.buddy);
    prefs=Shiling.normalize(data.prefs);localPlot=Shiling.plot(prefs)!;
    const plot=Shiling.plot(data.sharedPlot);
    if(plot){
      Object.assign(prefs,plot);pairing=true;updating=true;redraw();
      try{await remote("read");}catch{offline=true;}
      finally{updating=false;}
    }
    redraw();
  }).catch(()=>{redraw();toast("无法载入设置，请重新打开扩展");});
})();
