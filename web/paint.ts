namespace Shiling {
  export interface MotionAPI {
    memory:{buffer:ArrayBuffer};
    sh_grab(x:number,y:number,px:number,py:number,t:number):void;
    sh_pull(px:number,py:number,t:number):void;
    sh_drop(t:number,animate:number):number;
    sh_step(t:number,left:number,top:number,right:number,bottom:number,animate:number):number;
    sh_pose():number;
  }
  interface SceneAPI extends MotionAPI {
    sh_data():number;
    sh_reset():void;
    sh_scene(id:number,w:number,h:number,r:number,t:number,d:number,a:number,x:number,y:number,f:number,c:number):number;
    sh_touch(x:number,t:number,p:number):void;
    sh_life(clock:number,age:number,fed:number,crop:number,prop:number,reverse:number):void;
  }
  const motion=window.matchMedia("(prefers-reduced-motion: reduce)");
  export const margin=12,foot=16,air=110;
  const inks=new Map<number,string>();
  function css(value:number):string {
    let found=inks.get(value);
    if(!found){
      if(inks.size>256)inks.clear();
      found="#"+value.toString(16).padStart(6,"0");inks.set(value,found);
    }
    return found;
  }
  function trace(ctx:CanvasRenderingContext2D,buffer:Float32Array) {
    ctx.lineJoin="round";ctx.lineCap="round";
    for(let k=0;k<buffer.length;){
      const mode=buffer[k],n=buffer[k+1],rgb=css(buffer[k+2]),weight=buffer[k+4];
      ctx.globalAlpha=buffer[k+3];k+=5;
      const a=buffer[k],b=buffer[k+1],c=buffer[k+2],d=buffer[k+3];
      if(mode===4){
        const glow=ctx.createRadialGradient(a,b,0,a,b,c);
        glow.addColorStop(0,rgb);glow.addColorStop(.29,rgb+"75");
        glow.addColorStop(.64,rgb+"1c");glow.addColorStop(1,rgb+"00");
        ctx.fillStyle=glow;ctx.fillRect(a-c,b-d,2*c,2*d);
      }else{
        ctx.beginPath();
        if(mode===2||mode===3)ctx.ellipse(a,b,c,d,0,0,Math.PI*2);
        else{
          ctx.moveTo(a,b);
          for(let j=1;j<n;j++)ctx.lineTo(buffer[k+j*2],buffer[k+j*2+1]);
        }
        if(mode===0||mode===3){ctx.strokeStyle=rgb;ctx.lineWidth=weight;ctx.stroke();}
        else{ctx.fillStyle=rgb;ctx.fill();}
      }
      k+=2*n;
    }
    ctx.globalAlpha=1;
  }
  export class Painter {
    private api?:SceneAPI;
    get physics():MotionAPI{return this.api!;}
    private ctx:CanvasRenderingContext2D;
    private prefs=defaults;
    private playing=false;
    private raf=0;
    private timer=0;
    private width=0;
    private height=0;
    private radius=20;
    private dpi=1;
    private last=0;
    private t=7;
    private story=0;
    private pauseUntil=0;
    private x=-500;
    private y=-500;
    private lastX=-1;
    private impact=-10;
    private current=-1;
    private site="";
    private previewNight?:boolean;
    private frozen=false;
    private nextDate=0;
    constructor(private layer:HTMLCanvasElement){
      this.ctx=layer.getContext("2d",{alpha:true})!;
      this.api=ShilingScene() as SceneAPI;
      motion.addEventListener("change",this.restart);
    }
    configure(p:UserPrefs,site="",previewNight?:boolean){
      this.site=site;this.prefs=p;this.nextDate=0;
      this.previewNight=!site?previewNight:undefined;
      this.layer.style.opacity=String(p.opacity/100);this.restart();
    }
    pause(frozen:boolean){
      this.frozen=frozen;
      if(frozen){cancelAnimationFrame(this.raf);clearTimeout(this.timer);this.last=0;}
      else this.restart();
    }
    size(w:number,h:number,r:number){
      const dpi=Math.min(2,devicePixelRatio||1);
      if(w===this.width&&h===this.height&&r===this.radius&&dpi===this.dpi)return;
      this.width=w;this.height=h;this.radius=r;this.dpi=dpi;
      this.layer.width=Math.round((w+2*margin)*dpi);this.layer.height=Math.round((air+h+foot)*dpi);
      this.layer.style.width=w+2*margin+"px";this.layer.style.height=air+h+foot+"px";
      this.restart();
    }
    typing(){this.pauseUntil=performance.now()+1400;}
    replay(){this.story=9;this.pauseUntil=0;this.restart();}
    pointer(x:number,y:number){
      if(!this.playing||this.frozen||!this.prefs.interactive||motion.matches||this.prefs.fps===0)return;
      this.x=x;this.y=y;
      if(x<0||x>this.width||y<-18||y>16){this.lastX=-1;return;}
      const diff=this.lastX<0?28:Math.abs(x-this.lastX);
      if(diff>=5&&this.t-this.impact>.12){
        this.api?.sh_touch(x,this.t,Math.min(1.3,.42+diff*.017));
        this.impact=this.t;this.lastX=x;
      }
    }
    show(active:boolean){
      if(active===this.playing)return;
      this.playing=active;
      this.layer.hidden=!active;
      this.restart();
    }
    private restart=()=>{
      cancelAnimationFrame(this.raf);clearTimeout(this.timer);this.last=0;
      if(this.playing&&this.api&&this.width>0)this.paint(performance.now());
    };
    private paint=(ms:number)=>{
      const p=this.prefs;
      if(!this.api||!this.playing||!this.width)return;
      const run=p.fps>0&&!motion.matches;
      if(ms>=this.nextDate){
        const next=index(p,this.site);
        if(next!==this.current){
          this.current=next;this.t=7.2;this.story=this.site?0:7.2;this.impact=-10;this.lastX=-1;this.api.sh_reset();
        }
        this.nextDate=ms+5000;
      }
      const writing=ms<this.pauseUntil;
      const dt=this.last&&run?Math.min(100,Math.max(0,ms-this.last))/1000:0;
      this.t+=dt*p.speed/100*(writing?.34:1);
      if(!writing)this.story+=dt;
      this.last=ms;
      const input=run&&p.interactive;
      const now=Date.now(),hour=new Date(now).getHours();
      const night=this.previewNight??(hour>=19||hour<6);
      const flags=(p.corners?1:0)|(input?2:0)|4|(p.visitors?0:8)|(p.pasture?16:0)|
        (night?32:0)|(run?0:64);
      this.api.sh_life(run?this.story:0,p.planted?Math.max(0,now-p.planted)/3600000:0,
        p.fed&&now>=p.fed?(now-p.fed)/1000:-1,p.crop,p.prop,Number(p.reverse));
      const n=this.api.sh_scene(this.current,this.width,this.height,this.radius,run?this.t:8,
          p.density/100,p.level/100,input?this.x:-500,input?this.y:-500,flags,p.color?parseInt(p.color,16):0xffffffff);
      const ctx=this.ctx;
      ctx.setTransform(this.dpi,0,0,this.dpi,margin*this.dpi,air*this.dpi);
      ctx.clearRect(-margin,-air,this.width+2*margin+1,this.height+air+foot+1);
      trace(ctx,new Float32Array(this.api.memory.buffer,this.api.sh_data(),n));
      // Match the native layer's inner exclusion zone, including the glow of a lamp.
      if(this.height>24&&this.width>24)ctx.clearRect(12,12,this.width-24,this.height-24);
      if(this.frozen)return;
      if(run){
        const wait=1000/(writing?Math.min(15,p.fps):p.fps)-14-(performance.now()-ms);
        const request=()=>{this.raf=requestAnimationFrame(this.paint);};
        if(wait<4)request();else this.timer=window.setTimeout(request,wait);
      }else{
        const now=new Date(),target=new Date(now);target.setHours(24,0,1,0);
        this.timer=window.setTimeout(()=>{this.nextDate=0;this.restart();},
          Math.min(p.pasture?60000:86400000,target.getTime()-now.getTime()));
      }
    };
    dispose(){this.show(false);motion.removeEventListener("change",this.restart);}
  }
}
