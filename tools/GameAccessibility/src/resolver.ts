import {isDeepStrictEqual as equal} from "node:util"
import {convert,requireThat,Row} from "./domain"
import {canonical,normalized,validate,wishes} from "./validate"

/** @brief Report an unevaluated restriction separately from a known mismatch. */
function matches(scope:Row, context:Row):"yes"|"no"|"unknown" {
    let missing=false
    for (const k of Object.keys(scope)) {
        const actual=context[k==="mods" ? k : k.slice(0,-1)]
        if (actual===undefined) missing=true
        else if (k==="mods" ? !scope.mods.every((m:string)=>actual.includes(m)) : !scope[k].includes(actual)) return "no"
    }
    return missing?"unknown":"yes"
}

/** @brief Bind the evaluation to a specific installation and reject contradictory context. */
export function contextOf(doc:Row,input:Row):Row {
    requireThat(input && typeof input==="object" && !Array.isArray(input),"invalid context")
    const ctx:Row={...input}
    for (const [k,v] of Object.entries(ctx)) {
        if (k==="mods") requireThat(Array.isArray(v) && v.every(a=>typeof a==="string" && /^[a-z][a-z0-9_-]*$/.test(a)) && new Set(v).size===v.length,"invalid mods")
        else requireThat(["platform","device","language","mode","build"].includes(k) && typeof v==="string" && v.trim(),"invalid context "+k)
    }
    for (const k of ["platform","build"]) {
        if (doc[k]!==undefined) {
            requireThat(ctx[k]===undefined || ctx[k]===doc[k],"wrong "+k+" for "+doc.gameId)
            ctx[k]=doc[k]
        }
    }
    return ctx
}

/** @brief Select an entire contextual declaration. Missing context never authorizes a base write. */
export function effective(doc:Row,r:Row,context:Row):Row {
    validate("manifest",doc,r)
    const ctx=contextOf(doc,context)
    const caps=normalized(r,doc.features)
    const selected=new Set<string>()
    const uncertain=new Set<string>()
    for (const layer of doc.overrides??[]) {
        const match=matches(layer.when,ctx)
        if (match==="no") continue
        const rows=normalized(r,layer.features)
        for (const id of Object.keys(rows)) {
            if (match==="unknown") uncertain.add(id)
            else {
                requireThat(!selected.has(id),"overlapping overrides "+id)
                selected.add(id)
                caps[id]=rows[id]
            }
        }
    }
    for (const id of uncertain) caps[id]={status:"unknown",note:"missing override context"}
    for (const id of Object.keys(caps)) {
        const cap=caps[id]
        const match=matches(cap.restrictions??{},ctx)
        if (match!=="yes") caps[id]={status:match==="no"?"not_applicable":"unknown",note:"restriction: "+match}
    }
    return caps
}

/** @brief A candidate has no side effects. Missing evidence is distinct from an explicit limitation. */
function candidate(doc:Row,cap:Row,wish:Row):Row {
    const res:Row={priority:wish.priority,requested:wish.value,support:cap.status,outcome:"unknown",reason:"no-declaration"}
    for (const k of ["implementation","note","sources","confidence","requiresRestart","adjustableDuringGameplay","disablesAchievements"]) {
        if (k in cap) res[k]=cap[k]
    }
    if (!res.sources && doc.sources) res.sources=doc.sources
    if (doc.provenance==="unverified" || cap.confidence==="low") return {...res,reason:"insufficient-evidence"}
    if (cap.status==="unknown") return {...res,reason:cap.note??res.reason}
    if (["unsupported","not_applicable"].includes(cap.status)) return {...res,outcome:"incompatible",reason:cap.status}
    if ("fixed" in cap) {
        if (!equal(wish.value,cap.fixed)) return {...res,outcome:"incompatible",reason:"fixed-value"}
        return {...res,outcome:cap.status==="partial"?"partial":"met",matched:cap.fixed,reason:"fixed-value"}
    }
    if (!cap.mapping) return {...res,reason:"no-semantic-mapping"}
    const point=convert(cap,wish)
    if (!point) return {...res,outcome:"incompatible",reason:"no-declared-value"}
    const approximate=!equal(point.intent,wish.value)
    return {...res,outcome:approximate||cap.status==="partial"?"partial":"met",
        reason:approximate?"approximation":cap.status==="partial"?"limited-scope":"exact",
        target:cap.target,native:point.native,matched:point.intent}
}

/** @brief Remove rejected proposals entirely, retaining diagnostic evidence and requested priority. */
function reject(res:Row,reason:string,unknown=false):void {
    res.reason=reason
    res.outcome=unknown?"unknown":"incompatible"
    delete res.native
    delete res.target
    delete res.matched
}

/** @brief Require an explicit, exact, acyclic dependency chain. Never silently enable other settings. */
function dependencies(id:string,r:Row,caps:Row,results:Row,visiting:Set<string>,done:Set<string>):void {
    if (done.has(id) || !("matched" in results[id])) return
    if (visiting.has(id)) {
        reject(results[id],"dependency-cycle")
        return
    }
    visiting.add(id)
    for (const dep of caps[id]?.dependencies??[]) {
        const name=canonical(r,dep.feature)
        const other=results[name]
        if (other) dependencies(name,r,caps,results,visiting,done)
        if (!other || other.outcome!=="met" || !equal(dep.equals,other.matched)) {
            reject(results[id],"dependency:"+name,!other||other.outcome==="unknown")
            break
        }
    }
    visiting.delete(id)
    done.add(id)
}

/** @brief Resolve portable requests into a dry-run plan. Conflicts and target collisions reject both sides. */
export function resolveProfile(doc:Row,profile:Row,r:Row,context:Row={}):Row {
    validate("preferences",profile,r)
    const ctx=contextOf(doc,context)
    const caps=effective(doc,r,ctx)
    const requests=wishes(r,profile)
    const results:Row=Object.create(null)
    const owners=new Map<string,string>()
    const rejected=new Map<string,string>()
    for (const id of Object.keys(requests).sort()) {
        const res=candidate(doc,caps[id]??{status:"unknown"},requests[id])
        results[id]=res
        if (res.target) {
            const previous=owners.get(res.target)
            if (previous) {
                rejected.set(previous,"target-collision")
                rejected.set(id,"target-collision")
            }
            owners.set(res.target,id)
        }
    }
    for (const id of Object.keys(results)) {
        if (!("matched" in results[id])) continue
        for (const conflict of caps[id]?.conflicts??[]) {
            const name=canonical(r,conflict.feature)
            if (results[name] && equal(results[name].matched,conflict.equals)) {
                rejected.set(name,"conflict:"+id)
                rejected.set(id,"conflict:"+name)
            }
        }
    }
    for (const [id,reason] of rejected) reject(results[id],reason)
    const done=new Set<string>()
    const settings:Row={}
    let ready=true
    for (const id of Object.keys(results)) {
        dependencies(id,r,caps,results,new Set(),done)
        const res=results[id]
        if (res.priority==="required" && res.outcome!=="met") ready=false
        if (res.target) settings[res.target]=res.native
    }
    const plan={schemaVersion:doc.schemaVersion,registryVersion:r.registryVersion,gameId:doc.gameId,
        provenance:doc.provenance,context:ctx,phase:"planned",ready,settings,results:{...results}}
    validate("runtime",plan,r)
    return plan
}

/** @brief Compare reported support in a shared context, retaining each game's evidence and provider. */
export function compare(games:Row[],r:Row,context:Row={},ids?:string[]):Row[] {
    const views=games.map(g=>effective(g,r,context))
    const keys=ids?.map(id=>canonical(r,id))??[...new Set(views.flatMap(o=>Object.keys(o)))].sort()
    return keys.map(id=>({id,games:games.map((g,i)=>({gameId:g.gameId,provenance:g.provenance,
        ...(views[i][id]??{status:"unknown"})}))}))
}

/** @brief Generate localized control descriptors only for explicitly configurable capabilities. */
export function menu(doc:Row,r:Row,context:Row={},locale="pt-BR"):Row[] {
    const caps=effective(doc,r,context)
    return Object.keys(caps).sort().filter(id=>caps[id].configuration && r.features[id]).map(id=>({
        id,label:r.features[id].labels?.[locale]??r.features[id].title,
        editable:doc.provenance!=="unverified" && caps[id].confidence!=="low" && !!caps[id].mapping,
        ...caps[id]
    }))
}

/** @brief Verify host readback for every proposed key. No writes occur in the resolver. */
export function confirm(doc:Row,profile:Row,r:Row,context:Row,readback:Row):Row {
    const plan=resolveProfile(doc,profile,r,context)
    requireThat(plan.ready,"unmet requirements")
    for (const key of Object.keys(plan.settings)) {
        requireThat(Object.hasOwn(readback,key) && equal(readback[key],plan.settings[key]),"readback mismatch "+key)
    }
    plan.phase="applied"
    validate("runtime",plan,r)
    return plan
}
