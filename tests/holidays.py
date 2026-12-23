"""Capture the 12 festival rims at a phone-width composer, using the offline preview's actual painter."""
from pathlib import Path
from playwright.sync_api import sync_playwright

root=Path(__file__).resolve().parents[1]/"artifacts"

with sync_playwright() as pw:
    browser=pw.chromium.launch(channel="chromium",headless=True)
    page=browser.new_page(viewport={"width":1184,"height":1220},locale="zh-CN",device_scale_factor=1.5)
    errors=[]
    page.on("pageerror",lambda e:errors.append(e))
    page.goto((root/"时令-窗沿小剧场.html").resolve().as_uri())
    page.evaluate("""()=>{
        const css=document.createElement("style");
        css.textContent=
          ".page-head{display:flex;align-items:center;gap:13px;height:92px;padding:0 45px}"+
          ".page-head img{width:34px}.page-head b{font-size:22px}.page-head strong{font-size:18px;font-weight:500;color:var(--sub);border-left:1px solid var(--line);padding-left:20px;margin-left:6px}"+
          ".page-head span{margin-left:auto;font-size:14px;color:var(--sub)}"+
          "#prints{display:grid;grid-template-columns:1fr 1fr;margin:0 24px}"+
          ".print{height:184px;position:relative;overflow:hidden;}"+
          ".print canvas{position:absolute;top:-18px;left:22px;pointer-events:none}"+
          ".print div{box-shadow:0 8px 25px -12px #121d3524;position:absolute;top:92px;left:34px;width:500px;height:66px;background:var(--paper);border:1px solid var(--line);display:flex;align-items:center;padding:0 26px;gap:18px;font-size:15px;color:var(--sub)}"+
          ".print b{font-size:17px;color:var(--ink);white-space:nowrap;font-weight:600}"+
          ".print span{margin-left:auto;color:var(--sub);font-size:13px;font-variant-numeric:tabular-nums;opacity:.75}";
        document.head.append(css);
        const all=document.createElement('section'),header=document.createElement('div'),mark=document.querySelector('.brand img').cloneNode();
        all.id='prints';header.className='page-head';
        header.append(mark);
        const a=document.createElement('b'),b=document.createElement('strong'),c=document.createElement('span');
        a.textContent='时令';b.textContent='节日的窗沿';c.id="caption";
        header.append(a,b,c);document.querySelector("main").hidden=true;document.body.append(header,all);
        window.painters=[];
        for(const t of ShilingCatalog.themes.slice(29)){
            const card=document.createElement('div'),box=document.createElement('div'),layer=document.createElement('canvas');
            card.className="print";
            const name=document.createElement('b'),index=document.createElement('span');
            name.textContent=t.name;index.textContent=String(t.i-28).padStart(2,'0');
            const radius=[23,31,17][t.i%3];
            box.style.borderRadius=radius+'px';
            box.append(name,t.desc,index);card.append(box,layer);all.append(card);
            const e=new Shiling.Painter(layer);
            e.size(500,66,radius);e.configure({...Shiling.defaults,theme:t.key});
            e.show(true);e.pause(true);
            painters.push(e);
        }
    }""")
    for dark,target in [(False,"节日浅色"),(True,"节日深色")]:
        page.evaluate("""dark=>{
            document.documentElement.toggleAttribute('data-night',dark);
            document.querySelector('#caption').textContent=dark?'深色 · 静息':'浅色 · 动作瞬间';
            const time=[.76,.83,1.83,1.96,1.36,1.68,1.81,1.45,1.81,.91,.94,2.72];
            painters.forEach((e,i)=>{
                e.story=dark?0:9+time[i];e.t=7.6;e.last=0;e.previewNight=dark;
                e.paint(15000);
            });
        }""",dark)
        assert page.locator(".print div").evaluate_all("bs=>bs.length===12&&bs.every(b=>b.scrollWidth<=b.clientWidth)")
        assert page.locator(".print canvas").evaluate_all("""cs=>cs.every(c=>{
            const ctx=c.getContext('2d');
            return !ctx.getImageData(39,186,c.width-78,c.height-234).data.some((x,i)=>i%4===3&&x!==0);
        })""")
        page.screenshot(path=root/("时令-"+target+".png"))
    assert not errors,errors
    browser.close()
print("Festival sheets OK")
