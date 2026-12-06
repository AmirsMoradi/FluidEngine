export async function request<T>(path:string,body?:unknown):Promise<T>{
  const response=await fetch(`/api/v1${path}`,{method:body===undefined?'GET':'POST',headers:{'Content-Type':'application/json'},body:body===undefined?undefined:JSON.stringify(body),signal:AbortSignal.timeout(25000)});
  const data=await response.json().catch(()=>({detail:'Invalid API response'}));
  if(!response.ok){const detail=data.detail;throw Error(typeof detail==='string'?detail:Array.isArray(detail)?detail.map((x:{loc?:unknown[];msg?:string})=>`${x.loc?.join('.')}: ${x.msg}`).join('; '):`HTTP ${response.status}`)}
  return data as T;
}
