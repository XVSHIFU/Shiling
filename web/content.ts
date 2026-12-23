(()=>{
  const site=Shiling.sites.find(s=>s.domain===location.hostname);
  if(!site||location.protocol!=="https:"||window.top!==window)return;
  if(window.__shilingV1){window.__shilingV1.check();return;}
  const editorSelectors:Record<string,string>={
    gpt:"#prompt-textarea, #thread-bottom [contenteditable=true], form [contenteditable=true][role=textbox], form textarea",
    gemini:"rich-textarea [contenteditable=true], .ql-editor[contenteditable=true], input-area-v2 [role=textbox], .text-input-field_textarea-wrapper textarea, form [contenteditable=true]",
    claude:'[data-testid="chat-input"], [data-testid="chat-input-ssr"], .ProseMirror[contenteditable=true], form [role=textbox][contenteditable=true]',
    deepseek:'textarea#chat-input, textarea[wrap], main textarea, [role=main] textarea, [contenteditable=true][role=textbox], textarea'
  };
  const anchors:Record<string,string>={
    gpt:'[data-testid="composer"], [data-type="unified-composer"], #composer-background, [class*="composer-bg"], [class*="bg-token-composer"]',
    gemini:'.input-area-container, .input-container, .input-area, .text-input-field, .input-area-v2, input-area-v2',
    claude:'[data-testid="composer"], [data-testid="chat-input-container"], [class*="bg-bg-000"][class*="rounded"]',
    deepseek:'[data-testid="composer"], [class*="chat-input-container"], [class*="input-wrapper"]'
  };
  const id=site.id, selector=editorSelectors[id];
  let disposed=false,permitted=false,prefs=Shiling.normalize(null);
  let editor:HTMLElement|null=null,box:HTMLElement|null=null;
  let dirty=true,observing=false,pending=0,delayed=0,scanAt=0,lastRect:DOMRect|null=null;
  const root=document.createElement("div");
  root.setAttribute("aria-hidden","true");root.setAttribute("data-shiling","1");
  root.style.cssText="position:fixed!important;display:block!important;inset:0!important;pointer-events:none!important;overflow:hidden!important;z-index:auto!important;contain:strict!important;background:transparent!important;border:0!important;padding:0!important;margin:0!important;";
  const shadow=root.attachShadow({mode:"closed"});
  const layer=document.createElement("canvas");
  layer.hidden=true;
  layer.style.cssText="position:absolute;left:0;top:0;pointer-events:none;display:none;";
  shadow.appendChild(layer);
  const engine=new Shiling.Painter(layer);
  const events=new AbortController();
  Shiling.grantFrames(shadow,events.signal);
  const buddy=new Shiling.WebBuddy(shadow,events.signal,engine.physics);
  let buddyOn=false;
  const observe=new ResizeObserver(()=>plan(true));
  function usable(node:HTMLElement){
    if(node.closest('[inert],[aria-hidden=true],[role=dialog],dialog,[role=search],[aria-disabled=true],aside,nav,header')||
       node.matches('textarea[disabled],textarea[readonly]')||node.closest("form")?.querySelector('input[type=password]'))return false;
    const b=node.getBoundingClientRect();
    return b.width>=92&&b.height>=8&&b.height<=innerHeight*.8&&b.bottom>0&&b.top<innerHeight&&getComputedStyle(node).visibility==="visible";
  }
  function locate(){
    const previousEditor=editor,previousBox=box;
    let best:HTMLElement|null=null,score=-1;
    for(const node of document.querySelectorAll<HTMLElement>(selector)){
      if(!usable(node))continue;
      const rect=node.getBoundingClientRect();
      const n=Number(node.matches("#prompt-textarea,#chat-input,[data-testid=chat-input],.ql-editor"))*3+
        (node===document.activeElement?1:0)+rect.width/innerWidth+rect.top/innerHeight;
      if(n>score){score=n;best=node;}
    }
    editor=best;box=null;
    if(best){
      let node:HTMLElement|null=best;
      const bounds=best.getBoundingClientRect();
      let high=-1;
      for(let depth=0;node&&depth<14&&node!==document.body;depth++,node=node.parentElement){
        const rect=node.getBoundingClientRect();
        if(rect.width>Math.max(440,bounds.width+384)||rect.height>bounds.height+222)break;
        if(rect.width<150||rect.height<32||rect.height>Math.min(620,innerHeight*.84)||rect.left< -1||rect.width>innerWidth+2)continue;
        const style=getComputedStyle(node),radius=parseFloat(style.borderTopLeftRadius)||0;
        const marked=node.matches(anchors[id]);
        const rounded=radius>=9;
        const isBar=node.tagName==="FORM"||node.matches("fieldset");
        const surface=style.backgroundColor!=="rgba(0, 0, 0, 0)"||style.boxShadow!=="none"||parseFloat(style.borderTopWidth)>0;
        if(!marked&&!rounded&&!isBar)continue;
        const s=(marked?6:0)+(rounded?8:0)+(surface?3:0)+(rect.height>=bounds.height+12?2:0)+(node.querySelector("button")?3:0)+
            Math.min(radius/20,1)-Math.abs(rect.width-bounds.width)/500-depth*.08;
        if(s>high){high=s;box=node;}
      }
    }
    if(observing&&editor===previousEditor&&box===previousBox)return;
    observe.disconnect();observing=true;
    if(editor)observe.observe(editor);
    if(box&&box!==editor)observe.observe(box);
  }
  // A portal may be rendered inside the page, next to the composer or by
  // another extension. Use page stacking first, then clip overlapping sheets.
  // Never change host styles or read a label, value or message.
  const popups='[role=menu],[role=listbox],[role=tooltip],[role=dialog],[role=alertdialog],[popover],dialog[open],[data-radix-popper-content-wrapper],[data-floating-ui-portal],[data-popper-placement]';
  const covers=new Set<HTMLElement>();
  const coverSize=new ResizeObserver(()=>plan());
  let cutout="",tracking=0,settle=0;
  function stackIndex(node:HTMLElement){
    let z="auto";
    for(let p:HTMLElement|null=node;p&&p!==document.body;p=p.parentElement){
      const s=getComputedStyle(p);
      if(s.zIndex!=="auto"&&(s.position!=="static"||p===node))z=s.zIndex;
      else if(s.position==="fixed"||s.position==="sticky"||s.isolation==="isolate"||
        s.transform!=="none"||s.filter!=="none"||Number(s.opacity)<1||s.contain.includes("paint"))z="auto";
    }
    return z;
  }
  function unwatch(){
    covers.clear();coverSize.disconnect();tracking=0;clearTimeout(settle);
  }
  function screen(b:DOMRect){
    const x0=b.left-Shiling.margin,y0=b.top-Shiling.air,
      w=Math.ceil(b.width)+2*Shiling.margin,h=Math.ceil(b.height)+Shiling.air+Shiling.foot;
    const holes:number[][]=[],seen=new Set<HTMLElement>(),next=new Set<HTMLElement>();
    const blockers:DOMRect[]=[];
    function consider(n:HTMLElement,hint=false){
      if(!box||seen.has(n)||n===root||n===box||n===editor||n.contains(box)||n===document.body||n===document.documentElement)return;
      seen.add(n);
      const control=buddyOn&&n.matches('a[href],button,[role="button"],[role="link"]')&&!box.contains(n);
      const named=hint||control||n.matches(popups);
      const s=getComputedStyle(n);
      if(s.visibility!=="visible"||s.display==="none"||s.opacity==="0")return;
      const floating=s.position==="absolute"||s.position==="fixed"||s.position==="sticky";
      if(!named&&!floating&&!(s.position==="relative"&&Number(s.zIndex)>0)&&n.tagName!=="IFRAME")return;
      const r=n.getBoundingClientRect();
      if(r.width<12||r.height<8)return;
      const offRim=r.left>=x0+w||r.right<=x0||r.bottom<=y0||r.top>=y0+h;
      const aboveRim=r.left<x0+w&&r.right>x0&&r.bottom>b.top-280&&r.top<b.top;
      if(offRim&&!(buddyOn&&(hint||aboveRim)))return;
      if(!named){
        if(r.width>=innerWidth*.98&&r.height>=innerHeight*.96)return;
        // Ignore the composer's own buttons, glow, background and tool strips.
        if(box.contains(n)&&r.left>=b.left-3&&r.right<=b.right+3&&r.top>=b.top-3&&r.bottom<=b.bottom+3)return;
        if(r.width<42&&r.height<38)return;
        if(n.tagName!=="IFRAME"&&s.zIndex==="auto"&&s.boxShadow==="none"&&s.backgroundColor==="rgba(0, 0, 0, 0)"&&
          s.backgroundImage==="none"&&!n.shadowRoot&&s.position!=="fixed")return;
      }
      // Many portal hosts are full-screen and transparent. Only their visible panel counts.
      if(r.width>=innerWidth*.98&&r.height>=innerHeight*.96&&s.pointerEvents==="none"&&s.backgroundColor==="rgba(0, 0, 0, 0)")return;
      next.add(n);
      if(buddyOn)blockers.push(r);
      if(offRim)return;
      holes.push([Math.max(0,Math.floor(r.left-x0-2)),Math.max(0,Math.floor(r.top-y0-2)),
        Math.min(w,Math.ceil(r.right-x0+2)),Math.min(h,Math.ceil(r.bottom-y0+2))]);
    }
    // Semantic popups include tooltips with pointer-events:none. For unmarked
    // floating panels sample the visible surface only on layout/hover changes.
    for(const n of document.querySelectorAll<HTMLElement>(popups))consider(n,true);
    const samples=Math.min(18,Math.ceil(w/65));
    const above=innerHeight>0&&b.top>4;
    for(const y of [b.top+4,b.bottom-6,b.bottom+6,above?b.top-22:-1,above?b.top-76:-1,...(buddyOn?[b.top-122,b.top-193]:[])]){
      if(y<0||y>=innerHeight)continue;
      for(let i=0;i<=samples;i++){
        const x=x0+8+(w-16)*i/samples;if(x<0||x>=innerWidth)continue;
        let element=document.elementFromPoint(x,y);
        if(element===root)element=document.elementsFromPoint(x,y).find(n=>n!==root)??null;
        while(element&&element!==box&&element!==editor&&element!==document.body&&element!==document.documentElement){
          if(element instanceof HTMLElement){
            if(seen.has(element)&&!next.has(element))break;
            consider(element);
          }
          element=element.parentElement;
        }
      }
    }
    for(const old of covers)if(!next.has(old)){coverSize.unobserve(old);covers.delete(old);}
    for(const n of next)if(!covers.has(n)){coverSize.observe(n);covers.add(n);}
    let mask="";
    if(holes.length){
      // Split at x edges and union y intervals. Intersecting popovers must not
      // cancel one another under the even-odd fill rule.
      const xs=Array.from(new Set(holes.flatMap(r=>[r[0],r[2]]))).sort((a,b)=>a-b);
      let path="M0 0H"+w+"V"+h+"H0Z";
      for(let i=1;i<xs.length;i++){
        const left=xs[i-1],right=xs[i];
        const on=holes.filter(r=>r[0]<right&&r[2]>left).sort((a,b)=>a[1]-b[1]);
        for(let j=0;j<on.length;j++){
          const top=on[j][1];let bot=on[j][3];
          while(j+1<on.length&&on[j+1][1]<=bot)bot=Math.max(bot,on[++j][3]);
          path+="M"+left+" "+top+"H"+right+"V"+bot+"H"+left+"Z";
        }
      }
      mask='path(evenodd, "'+path+'")';
    }
    if(cutout!==mask){cutout=mask;layer.style.clipPath=mask;}
    if(buddyOn)buddy.layout(b,blockers);
    if(performance.now()<tracking)plan();
  }
  function changed(){
    if(disposed||!permitted||prefs.paused||document.hidden)return;
    plan();
    clearTimeout(settle);
    settle=window.setTimeout(()=>plan(),180);
  }
  function moving(e:Event){
    if(!(e.target instanceof HTMLElement)||e.target===root||!lastRect||document.hidden)return;
    if(covers.has(e.target)||e.target.matches(popups)||/^(fixed|absolute)$/.test(getComputedStyle(e.target).position)){
      tracking=performance.now()+350;changed();
    }
  }
  function hide(){
    unwatch();
    layer.style.display="none";engine.show(false);buddy.hide();lastRect=null;
  }
  function refresh(){
    pending=0;
    if(disposed)return;
    if(document.hidden||!permitted||prefs.paused){hide();return;}
    if(dirty||!editor?.isConnected||!box?.isConnected){dirty=false;locate();scanAt=performance.now()+380;}
    if(!editor||!box||!usable(editor)){hide();return;}
    const modal=document.querySelector<HTMLElement>('dialog:modal,[aria-modal=true]:is([role=dialog],[role=alertdialog]):not([aria-hidden=true])');
    if(modal&&modal.getClientRects().length&&getComputedStyle(modal).visibility==="visible"){hide();return;}
    const b=box.getBoundingClientRect();
    if(b.width<150||b.width>4600||b.height<30||b.height>640||b.bottom<0||b.top>innerHeight||b.left>innerWidth||b.right<0){hide();return;}
    if(!root.isConnected)document.body.append(root);
    const z=stackIndex(box);
    if(root.style.zIndex!==z)root.style.setProperty("z-index",z,"important");
    screen(b);
    lastRect=b;
    const radius=parseFloat(getComputedStyle(box).borderTopLeftRadius)||18;
    const d=window.devicePixelRatio||1;
    layer.style.transform="translate("+Math.round((b.left-Shiling.margin)*d)/d+"px,"+Math.round((b.top-Shiling.air)*d)/d+"px)";
    layer.style.display="block";engine.size(b.width,b.height,Math.min(radius,b.height/2));engine.show(true);
  }
  function plan(scan=false){
    if(disposed||!permitted||prefs.paused||document.hidden)return;
    dirty=dirty||scan;
    if(!pending)pending=requestAnimationFrame(refresh);
  }
  function maybePanel(n:Node){
    if(!(n instanceof HTMLElement)||n===root)return false;
    if(n.matches(popups)||n.tagName==="IFRAME"||covers.has(n)||n.parentElement===document.body)return true;
    // A class-only panel may already exist and toggle from display:none on hover.
    return /^(absolute|fixed|sticky)$/.test(n.style.position||getComputedStyle(n).position);
  }
  const mutations=new MutationObserver(records=>{
    if(!permitted||prefs.paused||document.hidden)return;
    let structural=false,instant=false;
    for(const m of records){
      if(m.target===root)continue;
      if(m.type==="childList"){
        structural=true;
        if(covers.size||Array.from(m.addedNodes).some(maybePanel))instant=true;
      }else if(m.target instanceof HTMLElement){
        const node=m.target;
        if(m.attributeName!=="style"&&m.attributeName!=="class"||covers.has(node)||node.matches(popups)||
           node.style.position==="absolute"||node.style.position==="fixed"||node===box)instant=true;
      }
    }
    if(instant)plan();
    if(!structural)return;
    const delay=scanAt-performance.now();
    if(delay<=0||!box?.isConnected&&box!==null)plan(true);
    else if(!delayed)delayed=window.setTimeout(()=>{delayed=0;plan(true);},delay+16);
  });
  function connect(){
    mutations.disconnect();
    if(!permitted||prefs.paused||document.hidden){
      observe.disconnect();observing=false;cancelAnimationFrame(pending);pending=0;hide();return;
    }
    mutations.observe(document.documentElement,{childList:true,subtree:true,attributes:true,
      attributeFilter:["aria-expanded","aria-modal","aria-hidden","open","popover","hidden","class","style","data-state"]});
    plan(true);
  }
  const opts={passive:true,signal:events.signal};
  let shared=false,readTimer=0;
  function refreshPlot(){
    // Chromium can dispatch visibilitychange before the tab becomes active.
    // Coalesce focus and visibility events and keep the worker's active-tab check.
    clearTimeout(readTimer);
    if(document.hidden||!shared||!permitted||prefs.paused||!prefs.pasture)return;
    readTimer=window.setTimeout(()=>{
      if(!disposed&&!document.hidden&&shared&&permitted&&!prefs.paused&&prefs.pasture&&chrome.runtime?.id)
        void chrome.runtime.sendMessage({type:"garden",action:"read"}).catch(()=>{});
    },180);
  }
  document.addEventListener("visibilitychange",()=>{connect();refreshPlot();},opts);
  window.addEventListener("focus",refreshPlot,opts);
  // A timestamp alone suppresses movement. Never read the event's text or the editor value.
  document.addEventListener("input",e=>{
    if(e.target===editor||e.target instanceof Node&&editor?.contains(e.target)){engine.typing();buddy.typing();}
  },{...opts,capture:true});
  window.addEventListener("resize",()=>plan(true),opts);
  document.addEventListener("scroll",()=>plan(),{...opts,capture:true});
  document.addEventListener("focusin",()=>plan(true),opts);
  for(const event of ["pointerover","pointerout"])document.addEventListener(event,e=>{
    const b=lastRect,p=e as PointerEvent;
    if(b&&(covers.size||(p.clientX>=b.left-175&&p.clientX<=b.right+175&&p.clientY>=b.top-175&&p.clientY<=b.bottom+100)))changed();
  },{...opts,capture:true});
  document.addEventListener("toggle",changed,{...opts,capture:true});
  for(const event of ["transitionrun","animationstart"])document.addEventListener(event,moving,{...opts,capture:true});
  document.addEventListener("transitionend",()=>plan(true),opts);
  document.addEventListener("animationend",()=>plan(true),opts);
  document.addEventListener("pointermove",e=>{
    if(!lastRect||!prefs.interactive)return;
    engine.pointer(e.clientX-lastRect.left,e.clientY-lastRect.top);
  },opts);
  document.addEventListener("pointerleave",()=>engine.pointer(-500,-500),opts);
  function dispose(){
    if(disposed)return;
    disposed=true;events.abort();cancelAnimationFrame(pending);clearTimeout(delayed);clearTimeout(readTimer);clearInterval(health);
    unwatch();observe.disconnect();mutations.disconnect();engine.dispose();buddy.dispose();root.remove();
    delete window.__shilingV1;
    try{chrome.storage.onChanged.removeListener(changes);}catch{}
  }
  async function check(){
    try{
      const data=await chrome.storage.local.get(["prefs","allowed","sharedPlot","buddy"]);
      if(disposed)return;
      permitted=Array.isArray(data.allowed)&&data.allowed.includes(id);
      if(!permitted){dispose();return;}
      const before=shared&&prefs.pasture&&!prefs.paused;
      const plot=Shiling.plot(data.sharedPlot);
      shared=!!plot;prefs=Shiling.normalize(data.prefs);
      if(plot)Object.assign(prefs,plot);
      buddyOn=Shiling.buddy(data.buddy).enabled;
      if(buddyOn)root.removeAttribute("aria-hidden");else root.setAttribute("aria-hidden","true");
      buddy.configure(data.buddy,prefs.fps,shared);
      engine.configure(prefs,id);connect();
      if(!before)refreshPlot();
    }catch{dispose();}
  }
  function changes(c:any,area:string){if(area==="local"&&(c.prefs||c.allowed||c.sharedPlot||c.buddy))void check();}
  const health=window.setInterval(()=>{
    try{if(!chrome.runtime?.id)dispose();}catch{dispose();}
  },5000);
  window.__shilingV1={stop:dispose,check};
  chrome.storage.onChanged.addListener(changes);
  void check();
})();
