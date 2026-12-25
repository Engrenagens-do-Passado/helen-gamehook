import { isDeepStrictEqual as equal } from "node:util"

/** @brief JSON records are consumed only after the Draft 2020-12 structural check. */
export type Row = Record<string, any>

/** @brief Stop semantic validation at a named feature and keep the original document untouched. */
export function requireThat(ok: unknown, reason: string): asserts ok {
    if (!ok) throw new Error(reason)
}

/** @brief Native scalar kinds that can participate in bounded interval interpolation. */
export const numeric = new Set(["integer","float","duration","percentage","multiplier"])

/** @brief Precision guard for decimal steps such as 0.1 without broadening a control's bounds. */
export function close(a: number, b: number): boolean {
    return a === b || (Number.isFinite(a) && Number.isFinite(b) &&
        Math.abs(a-b) <= 8 * Number.EPSILON * Math.max(1, Math.abs(a), Math.abs(b)))
}

/** @brief Validate a value against the complete native or portable domain including its option set. */
export function fits(c: Row, v: any): boolean {
    if (v == null) return false
    if (numeric.has(c.type)) {
        if (!Number.isFinite(v) || (c.type === "integer" && !Number.isSafeInteger(v))) return false
        if ((c.min !== undefined && v < c.min) || (c.max !== undefined && v > c.max)) return false
        if (c.type === "duration" && v < 0) return false
        if (c.type === "percentage" && (v < 0 || v > 100)) return false
        if (c.step) {
            const tick = (v-(c.min ?? 0))/c.step
            if (!Number.isSafeInteger(Math.round(tick)) || !close(tick,Math.round(tick))) return false
        }
    } else {
        switch (c.type) {
            case "boolean": if (typeof v !== "boolean") return false; break
            case "enum": case "preset": if (!["string","number","boolean"].includes(typeof v)) return false; break
            case "color": if (typeof v !== "string" || !/^#[0-9a-f]{6}([0-9a-f]{2})?$/i.test(v)) return false; break
            case "vector": if (!Array.isArray(v) || v.length !== c.dimensions || !v.every(Number.isFinite)) return false; break
            case "range": if (!Array.isArray(v) || v.length !== 2 || !v.every(Number.isFinite) || v[0]>v[1]) return false; break
            case "curve": if (!Array.isArray(v) || v.length < 2 || !v.every((p,i) =>
                Array.isArray(p) && p.length === 2 && p.every(Number.isFinite) && (!i || p[0]>v[i-1][0]))) return false; break
            case "binding": if (typeof v !== "object" || Array.isArray(v) ||
                !["device","control"].every(k=>typeof v[k] === "string" && v[k].trim())) return false; break
            case "flags": if (!Array.isArray(v) || new Set(v).size !== v.length || !v.every(x=>c.options.includes(x))) return false; break
            case "array": if (!Array.isArray(v)) return false; break
            case "object": if (typeof v !== "object" || Array.isArray(v)) return false; break
            default: return false
        }
    }
    if (c.type !== "flags" && c.options && !c.options.some((o:unknown)=>equal(o,v))) return false
    for (const rule of c.constraints ?? []) {
        if (rule.kind === "requiredKey") {
            if (!Object.hasOwn(v, rule.value)) return false
        } else {
            const length=typeof v==="string" ? Array.from(v).length : v.length
            if (length===undefined || (rule.kind.startsWith("min") ? length < rule.value : length > rule.value)) return false
        }
    }
    return true
}

/** @brief Check consistency of the declared domain even if no default is supplied. */
export function domain(c: Row, id: string): void {
    const scalar = numeric.has(c.type)
    requireThat(scalar || !["min","max","step"].some(k=>k in c),id+" bounds require scalar")
    requireThat(c.dimensions === undefined || c.type === "vector",id+" invalid dimensions")
    requireThat(c.min === undefined || c.max === undefined || c.min<=c.max,id+" reversed bounds")
    if (c.type === "integer") requireThat(["min","max","step"].every(k=>!(k in c)||Number.isSafeInteger(c[k])),id+" integer bounds")
    if (c.type === "percentage") requireThat((c.min??0)>=0 && (c.min??0)<=100 && (c.max??100)>=0 && (c.max??100)<=100,id+" percentage bounds")
    if (c.type === "duration") requireThat((c.min??0)>=0 && (c.max??0)>=0,id+" negative duration")
    let shortest=c.type==="curve" ? 2 : c.type==="range" ? 2 : c.dimensions??0
    let longest=c.type==="flags" ? c.options.length : c.type==="range" ? 2 : c.dimensions??Infinity
    for (const rule of c.constraints??[]) {
        const valid = rule.kind === "requiredKey" ? ["binding","object"].includes(c.type) && typeof rule.value === "string" :
            Number.isSafeInteger(rule.value) && (rule.kind.endsWith("Items") ?
                ["array","curve","vector","range","flags"].includes(c.type) : ["enum","preset","color"].includes(c.type))
        requireThat(valid, id+" invalid constraint")
        if (rule.kind.startsWith("min")) shortest=Math.max(shortest,rule.value)
        if (rule.kind.startsWith("max")) longest=Math.min(longest,rule.value)
        requireThat(shortest<=longest,id+" impossible length")
    }
    for (const option of c.options??[]) {
        requireThat(c.type==="flags" ? typeof option==="string" : fits(c,option),id+" invalid option")
    }
    for (const k of ["recommended","default"]) if (k in c) requireThat(fits(c,c[k]),id+" invalid "+k)
}

/** @brief Ensure mappings are explicit, unambiguous, bounded and monotone for continuous axes. */
export function mapping(id: string, intent: Row, cap: Row): void {
    const c=cap.configuration
    const map=cap.mapping
    if ("fixed" in cap) requireThat(!c && fits(intent,cap.fixed),id+" invalid fixed value")
    if (!c) return
    domain(c,id)
    if (!map) return
    if (map.kind==="identity") {
        requireThat(intent.type===c.type && intent.unit===c.unit,id+" identity requires matching type and unit")
        return
    }
    const points:Row[]=map.points
    const continuous=map.kind==="piecewise"
    if (continuous) requireThat(numeric.has(intent.type) && numeric.has(c.type) && !c.options && points.length>=2,id+" numeric curve required")
    for (const [i,p] of points.entries()) {
        requireThat(fits(intent,p.intent) && fits(c,p.native),id+" point outside domain")
        requireThat(!points.slice(0,i).some(q=>equal(p.intent,q.intent)||equal(p.native,q.native)),id+" ambiguous mapping")
        if (i && continuous) requireThat(p.intent>points[i-1].intent &&
            Math.sign(p.native-points[i-1].native)===Math.sign(points[1].native-points[0].native),id+" nonmonotone mapping")
    }
}

/** @brief Interpolate one segment in either direction. Extrapolation would invent semantics. */
function interpolate(points: Row[], x: number, from: string, to: string): number | undefined {
    for (const [i,p] of points.entries()) {
        if (x===p[from]) return p[to]
        if (!i) continue
        const q=points[i-1]
        if (x>Math.min(p[from],q[from]) && x<Math.max(p[from],q[from])) {
            return q[to]+(x-q[from])/(p[from]-q[from])*(p[to]-q[to])
        }
    }
}

/** @brief Only explicit user permission allows an approximation, measured in portable units. */
export function convert(cap: Row, wish: Row): Row | undefined {
    const c=cap.configuration
    const m=cap.mapping
    const x=wish.value
    if (m.kind==="table") {
        const exact=m.points.find((p:Row)=>equal(p.intent,x))
        if (exact) return exact
        if (!wish.approximation || !Number.isFinite(x)) return
        const options:Row[]=m.points.filter((p:Row)=>Number.isFinite(p.intent) &&
            (wish.approximation==="nearest" || (wish.approximation==="at_most" ? p.intent<=x : p.intent>=x)))
        return options.sort((a,b)=>Math.abs(a.intent-x)-Math.abs(b.intent-x)||a.intent-b.intent)[0]
    }
    const raw=m.kind==="identity" ? x : interpolate(m.points,x,"intent","native")
    if (raw===undefined) return
    if (m.kind==="piecewise" && c.type==="integer" && close(raw,Math.round(raw)) && fits(c,Math.round(raw))) {
        return {native:Math.round(raw),intent:x}
    }
    if (fits(c,raw)) return {native:raw,intent:x}
    const step=c.step??(c.type==="integer"?1:undefined)
    if (!step || !wish.approximation || !Number.isFinite(raw)) return
    const start=c.min??0
    const tick=(raw-start)/step
    const candidates:Row[]=[]
    for (const index of [Math.floor(tick),Math.ceil(tick)]) {
        const native=Number((start+index*step).toPrecision(15))
        if (!fits(c,native)) continue
        const intent=m.kind==="identity"?native:interpolate(m.points,native,"native","intent")
        if (intent===undefined || (wish.approximation==="at_most" && intent>x) ||
            (wish.approximation==="at_least" && intent<x)) continue
        candidates.push({native,intent})
    }
    return candidates.sort((a,b)=>Math.abs(a.intent-x)-Math.abs(b.intent-x)||a.intent-b.intent)[0]
}
