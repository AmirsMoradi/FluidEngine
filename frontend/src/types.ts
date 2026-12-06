export interface Fluid { density:number; viscosity:number }
export interface Pipe { length:number; diameter:number; roughness:number; minor_k:number }
export interface Pump { shutoff_head:number; curve_k:number; max_flow_lps:number; efficiency:number }
export interface HydraulicNode { id:string; fixed:boolean; elevation:number; head:number; demand_lps:number; x:number; y:number }
export type Kind = 'pipe' | 'pump' | 'valve';
export interface Edge { id:string; source:string; target:string; kind:Kind; pipe:Pipe; pump:Pump }
export interface Project { version:1; name:string; fluid:Fluid; nodes:HydraulicNode[]; edges:Edge[] }
export interface NodeResult { id:string; head_m:number; pressure_kpa:number; supply_lps:number; continuity_residual_lps:number }
export interface EdgeResult { id:string; flow_lps:number; velocity_mps:number; reynolds:number; friction_factor:number; head_loss_m:number; pump_head_m:number; power_kw:number; energy_residual_m:number }
export interface Solution { iterations:number; max_residual_lps:number; max_energy_residual_m:number; nodes:NodeResult[]; edges:EdgeResult[]; warnings:string[] }
export const defaultFluid:Fluid={density:998.2,viscosity:0.001002};
export const defaultPipe:Pipe={length:10,diameter:0.05,roughness:0.000045,minor_k:1};
export const defaultPump:Pump={shutoff_head:20,curve_k:0.1,max_flow_lps:10,efficiency:0.7};
export const newEdge=(id:string,source:string,target:string,kind:Kind='pipe'):Edge=>({id,source,target,kind,pipe:{...defaultPipe,...(kind==='pump'?{length:0,minor_k:0}:kind==='valve'?{length:0,minor_k:5}:{})},pump:{...defaultPump}});
export const sampleProject=():Project=>({version:1,name:'Plant distribution loop',fluid:{...defaultFluid},nodes:[{id:'R1',fixed:true,elevation:0,head:8,demand_lps:0,x:100,y:240},{id:'J1',fixed:false,elevation:0,head:0,demand_lps:0,x:300,y:240},{id:'J2',fixed:false,elevation:3,head:0,demand_lps:2,x:540,y:125},{id:'J3',fixed:false,elevation:2,head:0,demand_lps:1.5,x:540,y:355},{id:'J4',fixed:false,elevation:4,head:0,demand_lps:1,x:790,y:240}],edges:[newEdge('M1','R1','J1','pump'),newEdge('P1','J1','J2'),newEdge('P2','J1','J3'),newEdge('P3','J2','J4'),newEdge('P4','J3','J4'),newEdge('V1','J2','J3','valve')]});
export const emptyProject=():Project=>({version:1,name:'Untitled network',fluid:{...defaultFluid},nodes:[{id:'R1',fixed:true,elevation:0,head:10,demand_lps:0,x:120,y:240}],edges:[]});
export const fmt=(n:number,d=3):string=>Number.isFinite(n)?Number(n.toFixed(d)).toLocaleString('en-US',{maximumFractionDigits:d}):'—';
export const apiPayload=(p:Project)=>({fluid:p.fluid,nodes:p.nodes.map(({x:_x,y:_y,...node})=>node),edges:p.edges});
export function parseProject(value:unknown):Project {
  const obj=(v:unknown):Record<string,unknown>=>{if(typeof v!=='object'||v===null||Array.isArray(v))throw Error('Expected object');return v as Record<string,unknown>};
  const number=(v:unknown):number=>{if(typeof v!=='number'||!Number.isFinite(v))throw Error('Expected finite number');return v};
  const id=(v:unknown):string=>{if(typeof v!=='string'||!/^[A-Za-z0-9_-]{1,48}$/.test(v))throw Error('Invalid identifier');return v};
  const p=obj(value);if(p.version!==1||typeof p.name!=='string'||!Array.isArray(p.nodes)||!Array.isArray(p.edges)||p.nodes.length<1||p.nodes.length>100||p.edges.length>300)throw Error('Unsupported or invalid project format');
  const f=obj(p.fluid);const nodes:HydraulicNode[]=p.nodes.map(v=>{const n=obj(v);if(typeof n.fixed!=='boolean')throw Error('Invalid node type');return{id:id(n.id),fixed:n.fixed,elevation:number(n.elevation),head:number(n.head),demand_lps:number(n.demand_lps),x:number(n.x),y:number(n.y)}});
  const edges:Edge[]=p.edges.map(v=>{const e=obj(v),pi=obj(e.pipe),pu=obj(e.pump);if(e.kind!=='pipe'&&e.kind!=='pump'&&e.kind!=='valve')throw Error('Invalid edge kind');return{id:id(e.id),source:id(e.source),target:id(e.target),kind:e.kind,pipe:{length:number(pi.length),diameter:number(pi.diameter),roughness:number(pi.roughness),minor_k:number(pi.minor_k)},pump:{shutoff_head:number(pu.shutoff_head),curve_k:number(pu.curve_k),max_flow_lps:number(pu.max_flow_lps),efficiency:number(pu.efficiency)}}});
  const ids=new Set(nodes.map(n=>n.id));if(ids.size!==nodes.length||new Set(edges.map(e=>e.id)).size!==edges.length||edges.some(e=>!ids.has(e.source)||!ids.has(e.target)||e.source===e.target))throw Error('Duplicate ID or invalid endpoint');
  return{version:1,name:p.name,fluid:{density:number(f.density),viscosity:number(f.viscosity)},nodes,edges};
}
