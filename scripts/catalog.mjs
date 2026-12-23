import fs from "node:fs";
import { Solar, Lunar } from "lunar-javascript";
import assert from "node:assert/strict";
import path from "node:path";
const out = process.argv[2] || "build/catalog";
fs.mkdirSync(out, {recursive:true});
const write = (file,s)=>fs.writeFileSync(path.join(out,file),s);
const hostRows=fs.readFileSync("shared/apps.txt","utf8").trim().split(/\r?\n/);
const extraStart=hostRows.findIndex(row=>row.startsWith("custom1|"));
assert.ok(extraStart>0&&hostRows.length===extraStart+8);
const apps=hostRows.map(row=>{
  const [id,name,exes,radius,enabled]=row.split("|");
  return ['L"'+id+'"','L"'+name+'"','L",'+exes.toLowerCase()+',"',radius,enabled].join(",");
});
write("apps.h","constexpr int extraStart="+extraStart+";\nconstexpr Host hosts[]={\n"+apps.map(x=>"{"+x+"}").join(",\n")+"\n};\n");
const themes = fs.readFileSync("shared/themes.txt","utf8").trim().split(/\r?\n/).map((line,i)=>{
  const [key,name,group,kind,ink,light,desc]=line.split("|");
  assert.ok(desc && /^[a-z]+$/.test(key) && /^[a-z]+$/.test(kind) && /^[0-9A-F]{12}$/.test(ink+light));
  return {i,key,name,group,kind,ink,light,desc};
});
const indexes = themes.map(t=>t.key);
assert.equal(new Set(indexes).size,41);
const kinds = Array.from(new Set(themes.map(t=>t.kind)));
const first=2000, last=2100;
const days = solar=>solar.getMonth()*100+solar.getDay();
const dates = {};
// Store local civil dates. Lunar festivals are drawn only on the regular lunar month.
for (let year=first; year<=last; year++){
  const terms=Solar.fromYmd(year,6,1).getLunar().getJieQiTable();
  const row=themes.slice(0,24).map(t=>{
    const d=terms[t.key==='dongzhi'?'DONG_ZHI':t.name];
    assert.equal(d.getYear(),year);
    return days(d);
  });
  const spring = Lunar.fromYmd(year,1,1).getSolar();
  row.push(101,days(spring),days(Lunar.fromYmd(year,1,15).getSolar()),214,
    days(Lunar.fromYmd(year,5,5).getSolar()),days(Lunar.fromYmd(year,7,7).getSolar()),
    days(Lunar.fromYmd(year,8,15).getSolar()),1001,1031,1225,0,days(spring.next(-1)));
  assert.equal(row.length,36);
  dates[year]=row;
}
assert.deepEqual(dates[2026].slice(0,24),[204,218,305,320,405,420,505,521,605,621,707,723,807,823,907,923,1008,1023,1107,1122,1207,1222,105,120]);
assert.deepEqual(dates[2026].slice(24),[101,217,303,214,619,819,925,1001,1031,1225,0,216]);
write("themes.h",`#pragma once
enum class Kind { ${kinds.join(",")} };
struct Theme { Kind kind; unsigned ink, light; };
constexpr Theme themes[] = {
${themes.map(t=>` {Kind::${t.kind},0x${t.ink},0x${t.light}}`).join(",\n")}
};
constexpr int themeCount=${themes.length};
`);
write("names.h","#pragma once\nconstexpr const wchar_t* themeKeys[]={"+indexes.map(k=>'L"'+k+'"').join(",")+"};\nconstexpr const wchar_t* themeNames[]={"+themes.map(t=>'L"'+t.name+'"').join(",")+"};\nconstexpr unsigned short dates[][36]={\n"+Object.values(dates).map(row=>"{"+row.join(",")+"}").join(",\n")+"\n};\n");
write("calendar.txt",Object.entries(dates).map(([year,row])=>[year,...row].join(",")).join("\n"));
const json=JSON.stringify({themes,dates});
write("catalog.json",json);
write("catalog.js","globalThis.ShilingCatalog="+json+";\n");
console.log("Offline calendar: "+first+"–"+last+", "+themes.length+" themes, "+kinds.length+" patterns.");
