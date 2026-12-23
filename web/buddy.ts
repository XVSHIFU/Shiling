namespace Shiling {
  const words=["我在这儿，慢慢来。","窗沿的阳光刚刚好。","我刚才偷偷伸了个懒腰。","咕噜，给你吹个泡泡。","借你的窗沿靠一会儿。"];
  const rand=(n:number)=>Math.floor(Math.random()*n);
  const clamp=(x:number,a:number,b:number)=>Math.max(a,Math.min(x,b));
  const tape=(key:string)=>ShilingPet.frames.find(x=>x.key===key)??ShilingPet.frames[0];

  // Keep a single decoded action in memory. The canvas contains only one tile,
  // never the full page. It uses the exact same frames as the native renderer.
  export class Actor {
    readonly canvas=document.createElement("canvas");
    private sheet:HTMLImageElement|null=null;
    private id=0;
    private start=0;
    private frame=-1;
    private scale=0;
    private dpr=1;
    private context=this.canvas.getContext("2d");
    clip=tape("idle");
    constructor(){
      this.canvas.style.cssText="display:block;width:100%;height:100%;pointer-events:none;user-select:none";
      this.canvas.setAttribute("aria-hidden","true");
    }
    load(clip:BuddyClip,width:number,refresh:()=>void){
      this.start=performance.now();this.frame=-1;
      if(this.clip.key===clip.key&&this.sheet){this.draw(width,false);return;}
      this.clip=clip;this.sheet=null;
      const image=new Image(),request=++this.id;
      image.onload=()=>{
        if(this.id!==request)return;
        this.sheet=image;this.start=performance.now();refresh();
      };
      image.onerror=()=>{if(this.id===request)this.canvas.width=0;};
      image.src=chrome.runtime.getURL("sprites/"+clip.key+".png");
    }
    draw(width:number,animate:boolean,time=performance.now()){
      const i=this.sheet,ctx=this.context,c=this.clip;
      if(!ctx||!i)return;
      const frame=animate?Math.floor(Math.max(0,time-this.start)*ShilingPet.rate/1000)%c.count:0;
      const dpr=Math.min(3,devicePixelRatio||1);
      if(width!==this.scale||this.dpr!==dpr){
        this.dpr=dpr;this.scale=width;this.frame=-1;
        this.canvas.width=Math.max(1,Math.round(c.w*width*dpr/ShilingPet.width));
        this.canvas.height=Math.max(1,Math.round(c.h*width*dpr/ShilingPet.width));
      }
      if(frame===this.frame)return;
      this.frame=frame;
      const w=this.canvas.width,h=this.canvas.height;
      ctx.imageSmoothingEnabled=true;ctx.imageSmoothingQuality="high";
      ctx.clearRect(0,0,w,h);
      ctx.drawImage(i,(frame%ShilingPet.columns)*c.w,Math.floor(frame/ShilingPet.columns)*c.h,c.w,c.h,0,0,w,h);
    }
    clear(){this.id++;this.sheet=null;this.frame=-1;this.scale=0;this.canvas.width=this.canvas.height=0;}
  }

  type Page="main"|"size"|"font"|"actions"|"groups";
  type Hole={left:number;top:number;right:number;bottom:number};
  export class WebBuddy {
    private actor=new Actor();
    private options=buddy(null);
    private home=document.createElement("button");
    private note=document.createElement("span");
    private menu=document.createElement("div");
    private minMotion=matchMedia("(prefers-reduced-motion: reduce)");
    private dark=matchMedia("(prefers-color-scheme: dark)");
    private motion=false;
    private visible=false;
    private started=false;
    private animation=0;
    private hiddenSince=0;
    private unload=0;
    private messageEnd=0;
    private until=0;
    private actionAt=0;
    private talkAt=0;
    private quiet=0;
    private wander=0;
    private startWalk=0;
    private targetWalk=0;
    private walkOffset=0;
    private rect:DOMRect|null=null;
    private holes:Hole[]=[];
    private offset=0;
    private left=0;
    private top=0;
    private size=124;
    private drag:{pointer:number,x:number,y:number,footY:number,active:boolean,caught:boolean}|null=null;
    private feet={x:0,y:0};
    // Free placement is local to this tab. Different sites have different controls.
    private parked:{x:number,y:number}|null=null;
    private inMotion=false;
    private motionFrame=0;
    private pose:Float32Array;
    private blockDoubleUntil=0;
    private anchor=[0,0];
    private group="日常";
    private pageIndex=0;
    private linked=false;
    private current="idle";
    private pointerTimer=0;
    private container:HTMLElement;
    private fps=30;
    constructor(root:ShadowRoot,signal:AbortSignal,private physics:MotionAPI){
      this.pose=new Float32Array(physics.memory.buffer,physics.sh_pose(),5);
      this.container=root.host as HTMLElement;
      const common='font-family:"Segoe UI","Microsoft YaHei UI",sans-serif;position:absolute;margin:0;box-sizing:border-box;letter-spacing:normal;text-align:left;color:#172740;border:1px solid #d9e1f0;background:#fff;box-shadow:0 3px 11px #1329421d;user-select:none;direction:ltr;';
      this.home.style.cssText="position:absolute;display:block;border:0;padding:0;margin:0;background:transparent;cursor:grab;touch-action:none;pointer-events:auto;outline-offset:2px;user-select:none";
      this.home.type="button";
      this.home.setAttribute("aria-label","小鲸，轻点互动，右键打开伙伴菜单");
      this.home.appendChild(this.actor.canvas);
      this.note.style.cssText=common+"border-radius:12px;pointer-events:none;overflow-wrap:anywhere;white-space:pre-wrap;line-height:1.55;font-weight:500;padding:7px 12px;max-width:min(310px,calc(100vw - 16px));";
      this.menu.style.cssText=common+"padding:5px;border-radius:13px;pointer-events:auto;min-width:184px;max-width:calc(100vw - 14px);max-height:calc(100vh - 14px);overflow:auto;overscroll-behavior:contain;font-size:15px;line-height:1.5";
      this.menu.setAttribute("role","menu");
      this.menu.setAttribute("aria-label","伙伴菜单");
      const palette=()=>{
        const dark=this.dark.matches;
        for(const item of [this.note,this.menu]){
          item.style.background=dark?"#1c273d":"#fff";
          item.style.color=dark?"#f1f6ff":"#172740";
          item.style.borderColor=dark?"#495b7c":"#d9e1f0";
        }
        this.dismiss();
      };
      this.dark.addEventListener("change",palette,{signal});palette();
      this.menu.style.display=this.note.style.display=this.home.style.display="none";
      root.append(this.home,this.note,this.menu);
      this.home.onpointerdown=e=>{
        if(!e.isTrusted)return;
        e.stopPropagation();this.dismiss();
        if(e.button!==0||this.drag)return;
        clearTimeout(this.pointerTimer);
        e.preventDefault();this.home.setPointerCapture(e.pointerId);
        const caught=this.inMotion;
        if(caught)this.stopMotion(true);
        this.physics.sh_grab(this.feet.x,this.feet.y,e.clientX,e.clientY,e.timeStamp);
        this.drag={pointer:e.pointerId,x:e.clientX,y:e.clientY,footY:this.feet.y,active:false,caught};
      };
      const track=(e:PointerEvent)=>{
        const d=this.drag;
        if(!e.isTrusted||!d||d.pointer!==e.pointerId||!this.rect)return;
        if(!d.active&&Math.max(Math.abs(d.x-e.clientX),Math.abs(d.y-e.clientY))>4){
          d.active=this.inMotion=true;this.wander=this.offset=this.messageEnd=0;
          this.home.style.cursor="grabbing";
          this.physics.sh_step(e.timeStamp,0,0,innerWidth,innerHeight,Number(this.motion));
          this.play("carry");
        }
        if(!d.active)return;
        for(const pt of e.getCoalescedEvents?.()??[])this.physics.sh_pull(pt.clientX,pt.clientY,pt.timeStamp);
        this.physics.sh_pull(e.clientX,e.clientY,e.timeStamp);
        this.requestMotion();
      };
      this.home.onpointermove=track;
      this.home.onpointerup=e=>{
        const d=this.drag;if(!d||e.pointerId!==d.pointer||!e.isTrusted)return;
        track(e);
        this.drag=null;this.home.style.cursor="grab";
        if(d.active){
          this.blockDoubleUntil=performance.now()+360;
          const thrown=this.physics.sh_drop(e.timeStamp,Number(this.motion));
          const b=this.rect;
          // A deliberate slow drop back on the sill keeps the old side preference.
          if(!thrown&&b&&e.clientX>b.left&&e.clientX<b.right&&Math.abs(d.footY+e.clientY-d.y-b.top)<15){
            this.stopMotion(false);
            this.returnHome(clamp(Math.round((e.clientX-b.left)*100/b.width),10,90));
            return;
          }
          this.requestMotion();return;
        }
        if(d.caught){this.blockDoubleUntil=performance.now()+360;return;}
        clearTimeout(this.pointerTimer);
        this.pointerTimer=window.setTimeout(()=>this.greet(),230);
      };
      this.home.onlostpointercapture=this.home.onpointercancel=()=>this.cancelDrag();
      this.home.onclick=e=>{
        e.stopPropagation();e.preventDefault();
        if(!e.detail&&e.isTrusted)this.open();
      };
      this.home.ondblclick=e=>{
        if(!e.isTrusted)return;
        clearTimeout(this.pointerTimer);e.preventDefault();e.stopPropagation();
        if(performance.now()>=this.blockDoubleUntil)void this.chat();
      };
      this.home.oncontextmenu=e=>{
        if(!e.isTrusted)return;
        e.stopPropagation();e.preventDefault();this.open(e.clientX,e.clientY);
      };
      this.menu.oncontextmenu=e=>e.preventDefault();
      this.menu.onpointerdown=e=>e.stopPropagation();
      this.menu.onkeydown=e=>{
        if(e.key==="Escape"){e.stopPropagation();this.dismiss();this.home.focus({preventScroll:true});return;}
        const list=Array.from(this.menu.querySelectorAll("button"));
        if(!["ArrowDown","ArrowUp","Tab"].includes(e.key))return;
        const n=list.indexOf(e.target as HTMLButtonElement);
        e.preventDefault();e.stopPropagation();
        list[(n+(e.key==="ArrowUp"||e.shiftKey?-1:1)+list.length)%list.length]?.focus();
      };
      document.addEventListener("pointerdown",e=>{if(e.target!==this.container)this.dismiss();},{signal,capture:true});
      window.addEventListener("blur",()=>{this.cancelDrag();this.dismiss();},{signal});
      this.minMotion.addEventListener("change",()=>this.configure(this.options,this.fps,this.linked),{signal});
    }
    private cancelDrag(){
      if(!this.drag)return;
      const id=this.drag.pointer;
      this.drag=null;this.home.style.cursor="grab";
      if(this.home.hasPointerCapture(id))this.home.releasePointerCapture(id);
      if(this.inMotion)this.stopMotion(false);
    }
    private requestMotion(){
      if(!this.motionFrame&&this.visible)this.motionFrame=requestAnimationFrame(this.moveFrame);
    }
    private moveFrame=()=>{
      this.motionFrame=0;
      if(!this.inMotion||!this.visible)return;
      const w=this.freeSize();
      const phase=this.physics.sh_step(performance.now(),.20*w,.49*w,innerWidth-.215*w,innerHeight-.012*w,Number(this.motion));
      if(phase===0){this.stopMotion(true);return;}
      this.place();this.requestMotion();
    };
    private stopMotion(keep:boolean){
      cancelAnimationFrame(this.motionFrame);this.motionFrame=0;
      this.inMotion=false;
      if(keep)this.parked={x:this.pose[0]/Math.max(1,innerWidth),y:this.pose[1]/Math.max(1,innerHeight)};
      this.schedule();this.play(this.options.sleep?"sleep":"idle");
    }
    private freeSize(){
      return Math.max(1,Math.min(this.options.size,innerWidth,innerHeight*1.6));
    }
    private returnHome(side=this.options.side){
      this.parked=null;this.offset=this.wander=0;
      this.save({side});
    }
    private save(changes:Partial<BuddyPrefs>){
      const next={...this.options,...changes};
      this.configure(next,this.fps,this.linked);
      void chrome.storage.local.set({buddy:next}).catch(()=>this.speak("未能保存。请重新加载时令扩展。"));
    }
    configure(raw:unknown,fps:number,linked:boolean){
      const next=buddy(raw);
      const prev=this.options;
      this.linked=linked;this.options=next;this.fps=fps;
      this.motion=fps>0&&!this.minMotion.matches;
      if(prev.side!==next.side||!next.enabled){
        this.cancelDrag();
        if(this.inMotion)this.stopMotion(false);
        this.parked=null;this.wander=this.offset=0;
      }
      this.note.style.fontSize=next.font+"px";
      if(!next.enabled){this.hide();return;}
      if(!prev.enabled||prev.sleep!==next.sleep||!this.started){
        this.play(next.sleep?"sleep":"idle");this.started=true;
        this.talkAt=performance.now()+15*60000;this.schedule();
      }
      if(!next.roam||!this.motion){this.wander=this.offset=0;}
      if(prev.font!==next.font&&this.visible)this.speak("这个字号看得清吗？");
      if(this.visible){this.place();this.run();}
    }
    private schedule(){this.actionAt=performance.now()+26000+rand(49000);}
    private play(key:string){
      this.current=key;
      const c=tape(key);
      this.until=(key==="idle"||key==="sleep")?0:performance.now()+1000*c.count/ShilingPet.rate;
      this.actor.load(c,this.size,()=>{if(this.visible){this.place();this.actor.draw(this.size,this.motion);}});
      if(this.visible)this.place();
    }
    private greet(){
      if(this.options.sleep){this.save({sleep:false});this.play("wake");return;}
      this.play(["wave","happy","giggle","look","stretch","fish"][rand(6)]);
      this.speak(words[rand(words.length)]);
    }
    private speak(message:string){
      this.note.textContent=message;this.messageEnd=performance.now()+clamp(3300+message.length*180,4800,14000);
      this.place();
    }
    private async chat(){
      if(!this.linked){this.speak("先到扩展「窗沿」连接桌面，就能在时令里聊天了。");return;}
      await this.openDesktop("chat");
    }
    private async openDesktop(action:"chat"|"buddy"){
      try{
        const result=await chrome.runtime.sendMessage({type:"garden",action});
        if(!result?.opened)this.speak(result?.error||"请确认已启动时令。");
      }catch{this.speak("请在扩展中检查桌面连接。");}
    }
    private dismiss(){
      if(this.menu.style.display==="none")return;
      this.menu.style.display="none";this.menu.replaceChildren();
    }
    private open(x=this.left+12,y=this.top+8){
      this.cancelDrag();
      if(this.inMotion)this.stopMotion(true);
      this.anchor=[x,y];this.messageEnd=0;
      this.note.style.display="none";this.build("main");
    }
    private build(page:Page){
      const m=this.menu;
      m.replaceChildren();
      const add=(title:string,act:()=>void,checked=false)=>{
        const b=document.createElement("button");
        b.type="button";b.setAttribute("role","menuitem");
        b.style.cssText="box-sizing:border-box;width:100%;display:block;word-break:keep-all;cursor:pointer;padding:7px 13px;margin:0;border:none;outline-offset:-2px;line-height:1.45;font:inherit;border-radius:7px;color:#1e304c;text-align:left;background:transparent;";
        b.textContent=title+(checked?"    ✓":"");
        b.style.color="inherit";
        const focus=()=>{b.style.backgroundColor=this.dark.matches?"#344762":"#edf3ff";};
        const blur=()=>{b.style.backgroundColor=checked?(this.dark.matches?"#263b58":"#f1f6ff"):"transparent";};
        b.onpointerenter=b.onfocus=focus;b.onpointerleave=b.onblur=blur;blur();
        b.onclick=e=>{e.preventDefault();e.stopPropagation();if(!e.isTrusted)return;this.dismiss();act();};
        m.appendChild(b);
      };
      const rule=()=>{const hr=document.createElement("div");hr.style.cssText="height:1px;margin:4px 8px;background:currentColor;opacity:.14";m.append(hr);};
      const p=this.options;
      if(page!=="main"){add("‹  返回",()=>this.build(page==="actions"?"groups":"main"));rule();}
      if(page==="main"){
        add("和小鲸对话",()=>void this.chat());
        add(p.sleep?"叫醒小鲸":"休息一会儿",()=>this.save({sleep:!p.sleep}));
        add("选个动作…",()=>this.build("groups"));rule();
        add("伙伴大小   "+Math.round(p.size*100/124)+"%",()=>this.build("size"));
        add("气泡字号   "+p.font,()=>this.build("font"));
        if(this.parked)add("回到输入框",()=>this.returnHome());
        add(p.side<50?"移到右边":"移到左边",()=>this.returnHome(p.side<50?81:19));
        add("自由漫游",()=>this.save({roam:!p.roam}),p.roam);
        add("主动说话",()=>this.save({voice:!p.voice}),p.voice);rule();
        if(this.linked)add("时令伙伴设置",()=>void this.openDesktop("buddy"));
        add("隐藏网页伙伴",()=>this.save({enabled:false}));
      }else if(page==="size"){
        for(const size of buddySizes)add(Math.round(size*100/124)+"%"+(size===124?"   默认":""),()=>this.save({size}),size===p.size);
      }else if(page==="font"){
        for(const font of bubbleSizes)add(font+(font===15?"   默认":""),()=>this.save({font}),font===p.font);
      }else if(page==="groups"){
        for(const group of ["日常","表情","玩耍","工作","节令","进食","表演"])
          add(group+"…",()=>{this.group=group;this.pageIndex=0;this.build("actions");});
      }else{
        const batch=ShilingPet.frames.filter(c=>c.group===this.group),n=this.pageIndex*8;
        if(n>0)add("上一页",()=>{this.pageIndex--;this.build("actions");});
        for(const c of batch.slice(n,n+8))add(c.label,()=>{
          if(p.sleep)this.save({sleep:false});
          if(c.key==="sleep")this.save({sleep:true});
          else this.play(c.key);
        },this.current===c.key);
        if(n+8<batch.length)add("下一页",()=>{this.pageIndex++;this.build("actions");});
      }
      m.style.display="block";
      m.style.left="7px";m.style.top="7px";
      m.style.left=clamp(this.anchor[0],7,innerWidth-m.offsetWidth-7)+"px";
      m.style.top=clamp(this.anchor[1],7,innerHeight-m.offsetHeight-7)+"px";
      m.scrollTop=0;
      m.querySelector("button")?.focus({preventScroll:true});
    }
    private covered(left:number,top:number,w:number,h:number){
      return this.holes.some(r=>left<r.right&&left+w>r.left&&top<r.bottom&&top+h>r.top);
    }
    private overlaps(b:DOMRect,x:number,y:number,w:number,h:number){
      return x<b.right&&x+w>b.left&&y<b.bottom&&y+h>b.top;
    }
    private restSpot(b:DOMRect,x:number,y:number,w:number,h:number){
      x=clamp(x,0,Math.floor(innerWidth-w));y=clamp(y,0,Math.floor(innerHeight-h));
      if(!this.overlaps(b,x,y,w,h))return [x,y];
      // Preserve the release point unless it would cover the actual composer.
      // Keep the original anchor so the pet can return when the box shrinks.
      return [[x,Math.floor(b.top-h-4)],[x,Math.ceil(b.bottom+4)],
              [Math.floor(b.left-w-4),y],[Math.ceil(b.right+4),y]]
        .filter(([l,t])=>l>=0&&t>=0&&l+w<=innerWidth&&t+h<=innerHeight)
        .sort(([l,t],[r,u])=>Math.abs(x-l)+Math.abs(y-t)-Math.abs(x-r)-Math.abs(y-u))[0];
    }
    private place(){
      if(!this.visible||!this.rect)return;
      const b=this.rect,p=this.options,c=this.actor.clip;
      const width=this.size=this.inMotion||this.parked?this.freeSize():Math.min(p.size,Math.floor((b.top-8)*2),Math.floor(b.width*.55));
      const s=width/ShilingPet.width,w=c.w*s,h=c.h*s;
      const mid=b.left+b.width/2;
      const ox=s*(c.x-ShilingPet.width/2),oy=s*(c.y-149);
      let left:number,top:number,transform="";
      if(this.inMotion){
        const [x,y,sx,sy,tilt]=this.pose;
        const angle=Math.abs(tilt)*Math.PI/180,cs=Math.cos(angle),sn=Math.sin(angle);
        const padX=((w*cs+h*sn)*sx-w)/2,padY=((h*cs+w*sn)*sy-h)/2;
        left=clamp(x+ox,padX,innerWidth-w-padX);
        top=clamp(y+oy,padY,innerHeight-h-padY);
        transform=" scale("+sx+","+sy+") rotate("+tilt+"deg)";
      }else if(this.parked){
        const spot=this.restSpot(b,Math.round(innerWidth*this.parked.x+ox+this.offset),Math.round(innerHeight*this.parked.y+oy),w,h);
        if(!spot){this.home.style.display=this.note.style.display="none";this.dismiss();return;}
        [left,top]=spot;
      }else{
        const end=Math.min(56,b.width*.095),gap=Math.min(120,b.width*.15);
        let center=b.left+b.width*p.side/100+this.offset;
        center=p.side<50?Math.min(center,mid-gap-w/2):Math.max(center,mid+gap+w/2);
        center=clamp(center,b.left+end+w/2,b.right-end-w/2);
        left=Math.round(center+ox);
        top=Math.floor(b.top-3-(Math.max(c.y+c.h,149)-c.y)*s);
      }
      this.left=left;this.top=top;
      const center=this.feet.x=left-ox;
      this.feet.y=top-oy;
      const covered=this.covered(left,top,w,h);
      if(!this.inMotion&&(covered||top<0||left<0||left+w>innerWidth)){
        this.home.style.display=this.note.style.display="none";
        this.dismiss();return;
      }
      const host=this.home.style;
      host.display="block";host.width=w+"px";host.height=h+"px";
      // Keep capture while crossing a popover. Never steal editor clicks in flight.
      host.opacity=covered?"0":"1";
      host.pointerEvents=covered||this.inMotion&&this.overlaps(b,left,top,w,h)?"none":"auto";
      host.transform="translate3d("+left+"px,"+top+"px,0)"+transform;host.left="0";host.top="0";
      this.actor.draw(width,this.motion);
      if(performance.now()<this.messageEnd&&!this.drag&&!this.inMotion&&this.menu.style.display==="none"){
        const note=this.note.style;
        note.display="block";note.left="0";note.top="0";note.width="max-content";
        const bw=this.note.offsetWidth,bh=this.note.offsetHeight;
        let x=clamp(center-bw/2,8,innerWidth-bw-8),y=top-bh-6;
        if(y<6){
          y=6;x=center<innerWidth/2?left+w+5:left-bw-5;
        }
        if(x<5||x+bw>innerWidth-5||y+bh>innerHeight||this.overlaps(b,x,y,bw,bh)||this.covered(x,y,bw,bh))note.display="none";
        else note.transform="translate("+Math.round(x)+"px,"+Math.round(y)+"px)";
      }else this.note.style.display="none";
    }
    private advance=()=>{
      this.animation=0;if(!this.visible)return;
      const t=performance.now(),p=this.options;
      if(this.menu.style.display==="none"&&!this.drag&&!this.inMotion){
        if(this.until&&t>=this.until)this.play(p.sleep?"sleep":"idle");
        if(this.messageEnd&&t>=this.messageEnd){this.messageEnd=0;this.note.style.display="none";}
        if(this.wander){
          const u=clamp((t-this.wander)/4200,0,1);
          this.offset=this.startWalk+(this.targetWalk-this.startWalk)*u*u*(3-2*u);
          if(u>=1){this.wander=0;this.play("idle");}
          this.place();
        }
        if(!p.sleep&&t>this.quiet&&!this.until&&!this.wander){
          if(p.voice&&t>this.talkAt){
            this.speak(words[rand(words.length)]);this.talkAt=t+900000;
          }else if(this.motion&&t>=this.actionAt){
            this.schedule();
            if(p.roam&&rand(3)>0){
              this.wander=t;this.startWalk=this.offset;this.targetWalk=(p.side<50?1:-1)*(this.offset===0?22+rand(32):0);
              this.play("walk");
            }else this.play(["look","stretch","music","fish","cat","play","yawn","spin"][rand(8)]);
          }
        }
      }
      this.actor.draw(this.size,this.motion,t);
      this.run();
    };
    private run(){
      if(this.animation||!this.visible)return;
      this.animation=window.setTimeout(this.advance,this.motion?Math.round(1000/ShilingPet.rate):300);
    }
    typing(){this.quiet=performance.now()+2600;}
    layout(rect:DOMRect,holes:Hole[]){
      if(!this.options.enabled||rect.width<235||rect.top<55||rect.top>innerHeight){this.hide();return;}
      if(this.rect&&(Math.abs(rect.top-this.rect.top)>2||Math.abs(rect.left-this.rect.left)>2||Math.abs(rect.width-this.rect.width)>2))this.dismiss();
      this.rect=rect;this.holes=holes;
      clearTimeout(this.unload);this.unload=0;
      this.visible=true;
      if(!this.started){this.started=true;this.play(this.options.sleep?"sleep":"idle");}
      if(this.hiddenSince){
        if(performance.now()-this.hiddenSince>10000){
          this.schedule();this.talkAt=performance.now()+900000;
        }
        this.hiddenSince=0;
      }
      this.place();this.run();
      if(this.inMotion)this.requestMotion();
    }
    hide(){
      this.dismiss();
      clearTimeout(this.pointerTimer);
      if(this.drag)this.cancelDrag();
      cancelAnimationFrame(this.motionFrame);this.motionFrame=0;
      if(!this.options.enabled)this.inMotion=false;
      this.rect=null;this.visible=false;
      this.note.style.display=this.home.style.display="none";
      clearTimeout(this.animation);this.animation=0;
      this.hiddenSince ||= performance.now();
      if(this.started&&!this.unload)this.unload=window.setTimeout(()=>{
        this.actor.clear();this.started=false;this.unload=0;
      },this.options.enabled?12000:50);
    }
    dispose(){this.hide();clearTimeout(this.pointerTimer);clearTimeout(this.unload);this.actor.clear();}
  }
}
