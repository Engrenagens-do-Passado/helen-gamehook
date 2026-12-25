import {readFileSync} from "node:fs"
import {resolve} from "node:path"
import {isDeepStrictEqual as equal} from "node:util"
import Ajv from "ajv/dist/2020"
import formats from "ajv-formats"
import {domain, fits, mapping, numeric, requireThat, Row} from "./domain"

/** @brief Resolve artifacts from the package, independently of the launcher's working directory. */
export const root=resolve(__dirname,"..")

/** @brief Read local JSON only. A document's schema hint never triggers a network request. */
export function read(path:string):Row {
    return JSON.parse(readFileSync(path,"utf8").replace(/^\uFEFF/,""),(k,v)=>{
        requireThat(!["__proto__","constructor","prototype"].includes(k),"reserved JSON key "+k)
        requireThat(typeof v!=="number"||Number.isFinite(v),"non-finite JSON number")
        return v
    })
}

/** @brief Compile the bundled schemas once. No coercion, mutation or implicit default insertion. */
const compiler=formats(new Ajv({strict:true,strictRequired:false,allowUnionTypes:true,allErrors:true}))
for (const name of ["configuration","registry","manifest","preferences","runtime"]) {
    compiler.addSchema(read(resolve(root,"schemas",name+".schema.json")),name)
}

/** @brief Separate syntax errors from failures in the versioned registry. */
export function structural(kind:string, data:Row):void {
    const check=compiler.getSchema(kind)
    requireThat(check, "unknown schema "+kind)
    requireThat(check(data),kind+": "+compiler.errorsText(check.errors,{separator:"\n"}))
}

/** @brief Verify that alias lookup is injective and replacement chains terminate. */
export function registry(path=resolve(root,"registry/features.json")):Row {
    const r=read(path)
    structural("registry",r)
    const aliases:Row=Object.create(null)
    for (const id of Object.keys(r.features)) {
        const f=r.features[id]
        domain(f.intent,id)
        for (const alias of f.aliases??[]) {
            requireThat(!Object.hasOwn(r.features,alias) && !aliases[alias],"alias collision "+alias)
            aliases[alias]=id
        }
        const seen=new Set([id])
        let next=f
        while (next.replacedBy) {
            requireThat(next.deprecated && Object.hasOwn(r.features,next.replacedBy) && !seen.has(next.replacedBy),id+" invalid replacement")
            seen.add(next.replacedBy)
            next=r.features[next.replacedBy]
        }
    }
    return {...r,aliases}
}

/** @brief Resolve synonyms but never infer a replacement for a deprecated concept. */
export function canonical(r:Row,id:string):string {
    const name=r.aliases[id]??id
    requireThat(Object.hasOwn(r.features,name)||/^x-[a-z0-9_-]+\./.test(name),"unregistered feature "+id)
    return name
}

/** @brief Reject conflicting declarations through an alias and its canonical ID. */
export function normalized(r:Row,rows:Row):Row {
    const out:Row=Object.create(null)
    for (const id of Object.keys(rows)) {
        const key=canonical(r,id)
        requireThat(!Object.hasOwn(out,key),"duplicate alias "+id)
        out[key]=rows[id]
    }
    return out
}

/** @brief Expand the compact preference notation without modifying the profile. */
export function wishes(r:Row,p:Row):Row {
    const rows=normalized(r,p.preferences)
    for (const id of Object.keys(rows)) {
        const v=rows[id]
        const wish=typeof v==="object"&&!Array.isArray(v) ? v : {priority:"preferred",value:v}
        const intent=r.features[id]?.intent
        if (intent) {
            requireThat(fits(intent,wish.value),id+" invalid portable value")
            if (wish.approximation) requireThat(numeric.has(intent.type),id+" approximation requires numeric intent")
        }
        rows[id]=wish
    }
    return rows
}

/** @brief Validate feature-level evidence and relations even for conditional overrides. */
function capabilities(r:Row,doc:Row,entries:Row):void {
    const rows=normalized(r,entries)
    for (const id of Object.keys(rows)) {
        const cap=rows[id]
        const intent=r.features[id]?.intent
        if (["supported","partial","unsupported"].includes(cap.status) &&
            !["hypothetical","unverified"].includes(doc.provenance)) {
            requireThat(cap.sources?.length||doc.sources?.length,id+" requires evidence")
        }
        if (cap.configuration && !cap.mapping) domain(cap.configuration,id)
        if (cap.mapping || "fixed" in cap) {
            requireThat(intent, id+" requires registered semantics before use")
            mapping(id,intent,cap)
        }
        for (const link of [...cap.dependencies??[],...cap.conflicts??[]]) {
            const name=canonical(r,link.feature)
            const field=r.features[name]
            requireThat(field && name!==id && fits(field.intent,link.equals),id+" invalid relation "+name)
        }
        for (const dep of cap.dependencies??[]) {
            requireThat(!(cap.conflicts??[]).some((x:Row)=>canonical(r,x.feature)===canonical(r,dep.feature) &&
                equal(x.equals,dep.equals)),id+" contradictory relations")
        }
    }
}

/** @brief Validate the result envelope and prevent orphaned or silently substituted native writes. */
function runtime(r:Row,doc:Row):void {
    const settings:Row=Object.create(null)
    let ready=true
    const results=normalized(r,doc.results)
    for (const id of Object.keys(results)) {
        const res=results[id]
        if (res.priority==="required" && res.outcome!=="met") ready=false
        const def=r.features[id]
        if (def) requireThat(fits(def.intent,res.requested),id+" invalid requested value")
        const resolved=["met","partial"].includes(res.outcome)
        requireThat(resolved===("matched" in res),id+" inconsistent match")
        if (resolved) requireThat(def && fits(def.intent,res.matched) && doc.provenance!=="unverified" &&
            res.confidence!=="low",id+" insufficient evidence for match")
        if (res.outcome==="met") requireThat(res.support==="supported" && equal(res.requested,res.matched),id+" not an exact match")
        if (res.outcome==="partial") requireThat(["partial","supported"].includes(res.support),id+" invalid partial support")
        if (res.target!==undefined || "native" in res) {
            requireThat(res.target && "native" in res && ["partial","met"].includes(res.outcome) &&
                !!def && fits(def.intent,res.matched) && !Object.hasOwn(settings,res.target),id+" inconsistent runtime target")
            settings[res.target]=res.native
        }
    }
    if (doc.phase==="applied") requireThat(doc.provenance!=="unverified" && doc.provenance!=="hypothetical" &&
        Object.keys(settings).length>0,"nothing verifiable to apply")
    requireThat(ready===doc.ready && (doc.phase!=="applied" || ready),"invalid readiness")
    requireThat(equal({...settings},doc.settings),"unaccounted native values")
}

/** @brief Enforce the catalog version, then validate rules that JSON Schema cannot express across documents. */
export function validate(kind:string,doc:Row,r:Row):void {
    structural(kind,doc)
    if (kind==="configuration") return domain(doc,"configuration")
    requireThat(doc.registryVersion===r.registryVersion,"registry version mismatch")
    if (kind==="preferences") wishes(r,doc)
    else if (kind==="manifest") {
        capabilities(r,doc,doc.features)
        for (const layer of doc.overrides??[]) capabilities(r,doc,layer.features)
    } else if (kind==="runtime") runtime(r,doc)
}
