declare const chrome:any;
declare function importScripts(...files:string[]):void;
interface ThemeRow {
  i:number; key:string; name:string; kind:string; group:string; ink:string; light:string; desc:string;
}
interface Catalog { themes:ThemeRow[]; dates:Record<number,number[]>; }
declare var ShilingCatalog:Catalog;
interface BuddyClip {key:string;label:string;group:string;w:number;h:number;x:number;y:number;count:number;}
declare var ShilingPet:{width:number;height:number;columns:number;rate:number;frames:BuddyClip[]};
interface BuddyPrefs {enabled:boolean;size:number;font:number;side:number;roam:boolean;voice:boolean;sleep:boolean;}
declare var ShilingScene:()=>unknown;
interface Window { __shilingV1?: { stop():void, check():void }; }
interface VisualStyle {
  theme:string; density:number; level:number; speed:number; opacity:number;
  interactive:boolean; corners:boolean; color:string;
}
interface FarmState {
  planted:number; fed:number; crop:number; prop:number; reverse:boolean;
}
interface UserPrefs extends VisualStyle, FarmState {
  pasture:boolean; visitors:boolean; paused:boolean; holidays:boolean; birthday:number; fps:number; overrides:Record<string,string>
}
