const {test}=require("node:test")
const assert=require("node:assert/strict")
const {read,registry,validate,normalized}=require("../dist/validate")
const {migrate,reference}=require("../dist/cli")
const {resolveProfile,compare,menu,confirm}=require("../dist/resolver")
const fs=require("node:fs")
const r=registry()

/** @brief Isolate each case from previous mutations, including nested mappings. */
function example(file) { return read("examples/"+file+".json") }
/** @brief Set one portable preference in an otherwise empty profile. */
function profile(id,value,priority="preferred",extra={}) {
    return {schemaVersion:"0.3.0",registryVersion:r.registryVersion,preferences:{[id]:{priority,value,...extra}}}
}
/** @brief Resolve one portable intensity with a specified game model and rounding policy. */
function shake(game,value,extra={}) {
    return resolveProfile(example("hypothetical/"+game),profile("camera.shake",value,"required",extra),r)
}
/** @brief Get a strongly scoped plan using the same portable captions across the two reviewed packs. */
function batman(id) {
    return resolveProfile(example("games/"+id),example("profiles/legendas"),r,example("contexts/"+id))
}

test("all 148 old identifiers survive and their examples migrate losslessly",()=>{
    const old=read("legacy/0.2/accessibility.schema.json")
    const ids=Object.keys(old.properties.features.properties)
    assert.equal(ids.length,148)
    for(const id of ids) assert.ok(r.features[id])
    for(const name of ["control-resonant","forza-motorsport-7","gta-vi"]) {
        const input=read("legacy/0.2/"+name+".json")
        const out=migrate(input,r)
        assert.deepEqual(out,example("migrated/"+name))
        for(const id of Object.keys(input.features)) {
            const {observed,...simple}=out.features[id]
            assert.deepEqual({...simple,...observed},input.features[id])
        }
        assert.equal(out.provenance,"unverified")
        assert.deepEqual(resolveProfile(out,example("profiles/legendas"),r).settings,{})
    }
    assert.deepEqual(migrate(read("legacy/0.1/control-resonant.json"),r),example("migrated/control-resonant"))
})
test("legacy 0.1 accepts old data and rejects unknown standard names",()=>{
    const old={schemaVersion:"0.1.0",gameId:"demo",title:"Demo",platform:"windows",features:{"text.subtitles":{status:"supported"}}}
    assert.equal(migrate(old,r).features["text.subtitles"].status,"supported")
    old.features["unknown.typo"]={status:"unknown"}
    assert.throws(()=>migrate(old,r))
})
test("four native representations and inverse nonlinear controls preserve exact semantics",()=>{
    for (const [game,expected] of Object.entries({percent:0,fraction:0,levels:"Off",switch:false,inverse:100})) {
        assert.equal(shake(game,0).settings.CameraShake,expected)
        assert.equal(shake(game,0).ready,true)
    }
    assert.equal(shake("inverse",.25).settings.CameraShake,90)
    assert.equal(shake("inverse",.75).settings.CameraShake,40)
    assert.equal(shake("fraction",.75).settings.CameraShake,.75)
    assert.equal(shake("percent",.75).settings.CameraShake,75)
})
test("approximation requires permission and never fulfills an exact requirement",()=>{
    assert.deepEqual(shake("levels",.4).settings,{})
    assert.equal(shake("switch",.4).ready,false)
    for(const [policy,native] of Object.entries({nearest:"Medium",at_most:"Low",at_least:"Medium"})){
        const plan=shake("levels",.4,{approximation:policy})
        assert.equal(plan.settings.CameraShake,native)
        assert.equal(plan.results["camera.shake"].outcome,"partial")
        assert.equal(plan.ready,false)
    }
    assert.equal(shake("inverse",.263,{approximation:"at_most"}).settings.CameraShake,90)
    assert.equal(shake("inverse",.263,{approximation:"at_least"}).settings.CameraShake,89)
    assert.throws(()=>shake("percent",1.1))
})
test("missing information never becomes unsupported or a speculative write",()=>{
    const game=example("games/knight")
    const req=profile("audio.mono",true,"required")
    assert.equal(resolveProfile(game,req,r).results["audio.mono"].outcome,"unknown")
    assert.equal(resolveProfile(game,req,r).ready,false)
    game.features["audio.mono"]={status:"unsupported"}
    assert.equal(resolveProfile(game,req,r).results["audio.mono"].outcome,"incompatible")
    game.features["audio.mono"]={status:"supported"}
    assert.equal(resolveProfile(game,req,r).results["audio.mono"].reason,"no-semantic-mapping")
    assert.throws(()=>resolveProfile(game,profile("audio.monoo",true),r))
    assert.equal(resolveProfile(game,profile("x-test.audio",true),r).results["x-test.audio"].outcome,"unknown")
})
test("scoped observations and game overrides require known matching context",()=>{
    const g=example("games/origins"),p=example("profiles/legendas"),c=example("contexts/origins")
    assert.deepEqual(resolveProfile(g,p,r).settings,{})
    assert.deepEqual(resolveProfile(g,p,r,{...c,mods:[]}).settings,{})
    assert.throws(()=>resolveProfile(g,p,r,{...c,build:"other"}))
    g.overrides.push(structuredClone(g.overrides[0]))
    assert.throws(()=>resolveProfile(g,p,r,c),/duplicate/)
    g.overrides.at(-1).when.builds=[g.build]
    assert.throws(()=>resolveProfile(g,p,r,c),/overlapping/)
    assert.throws(()=>resolveProfile(g,p,r,{mods:"all"}))
})
test("honor device restrictions and distinguish unknown context from not applicable",()=>{
    const g=example("hypothetical/percent")
    g.features["camera.shake"].restrictions={devices:["gamepad"]}
    const p=example("profiles/movimento")
    assert.equal(resolveProfile(g,p,r).results["camera.shake"].support,"unknown")
    assert.equal(resolveProfile(g,p,r,{device:"keyboard"}).results["camera.shake"].support,"not_applicable")
    assert.equal(resolveProfile(g,p,r,{device:"gamepad"}).settings.CameraShake,0)
})
test("aliases, localized menus, vendor fields and comparison are distinct from execution",()=>{
    assert.deepEqual(Object.keys(normalized(r,{"input.remapping":true})),["input.remap"])
    assert.throws(()=>normalized(r,{"input.remap":true,"input.remapping":false}),/duplicate/)
    const aa=example("games/asylum"),ctx=example("contexts/asylum")
    const rows=menu(aa,r,ctx,"en")
    assert.equal(rows.find(e=>e.id==="text.subtitle_opacity").label,"Subtitle background opacity")
    assert.ok(rows.every(e=>e.editable))
    assert.equal(compare([aa,example("games/city")],r,ctx,["text.subtitle_size"])[0].games[1].status,"unknown")
    aa.extensions={"x-test":{opaque:1}}
    validate("manifest",aa,r)
    aa.extensions={test:{}}
    assert.throws(()=>validate("manifest",aa,r))
})
test("both Batman outputs, dependencies and preservation of existing native choices",()=>{
    for (const id of ["origins","asylum"]) assert.deepEqual(batman(id),example("runtime/"+id))
    assert.equal(batman("origins").settings["origins.captionLanguage"],1)
    assert.equal(batman("asylum").settings["caption.background"],3)
    assert.equal(batman("asylum").settings["subtitle.change"],2)
    const g=example("games/asylum"),p=example("profiles/legendas"),c=example("contexts/asylum")
    p.preferences["text.subtitles"]=false
    const blocked=resolveProfile(g,p,r,c)
    assert.equal(blocked.ready,false)
    assert.equal(blocked.settings["caption.names"],undefined)
    assert.equal(blocked.settings["caption.colors"],undefined)
    assert.equal(blocked.settings["caption.enabled"],0)
})
test("City requires both the preview pack and preview mode and never advertises gameplay writes",()=>{
    const game=example("games/city-preview")
    const profile=example("profiles/legendas")
    const context=example("contexts/city-preview")
    for (const input of [{}, {...context,mods:[]}, {...context,mode:"single_player"}]) {
        const inactive=resolveProfile(game,profile,r,input)
        assert.equal(inactive.ready,false)
        assert.deepEqual(inactive.settings,{})
        assert.deepEqual(menu(game,r,input),[])
    }
    assert.deepEqual(resolveProfile(example("games/city"),profile,r,context).settings,{})
    assert.deepEqual(resolveProfile(game,profile,r,context),example("runtime/city-preview"))
    assert.equal(menu(game,r,context).length,5)
})
test("City campaign captions require the live mod and English HUD, independently of preview",()=>{
    const game=example("games/city")
    const profile=example("profiles/legendas")
    const context=example("contexts/city-live")
    assert.equal(context.mode,"single_player")
    for (const input of [{}, {...context,mods:[]}, {...context,mode:"caption_panel_test"},
                         {...context,mode:"caption_preview"}, {...context,mods:example("contexts/city-preview").mods},
                         {...context,language:"pt-BR"}, example("contexts/city-preview")]) {
        assert.deepEqual(resolveProfile(game,profile,r,input).settings,{})
    }
    assert.deepEqual(resolveProfile(game,profile,r,context).settings,{
        "city.captionLanguage":1,"city.names":1,"city.colors":1,"city.size":2,"city.background":3
    })
})
test("City preview settings reproduce both Proton readbacks and reject the wrong language",()=>{
    const game=example("games/city-preview")
    const context=example("contexts/city-preview")
    const pt=example("profiles/legendas")
    const en=example("profiles/preview-en")
    const ptRead=example("contexts/city-preview-ptbr-readback")
    const enRead=example("contexts/city-preview-en-readback")
    assert.deepEqual(confirm(game,pt,r,context,ptRead),example("runtime/city-preview-ptbr-receipt"))
    assert.deepEqual(confirm(game,en,r,context,enRead),example("runtime/city-preview-en-receipt"))
    assert.throws(()=>confirm(game,pt,r,context,enRead),/mismatch/)
    pt.preferences["text.subtitle_language"]={priority:"required",value:"fr"}
    const unsupported=resolveProfile(game,pt,r,context)
    assert.equal(unsupported.ready,false)
    assert.equal(unsupported.settings["city.captionLanguage"],undefined)
})
test("Origins v4 resolves five settings and the pack03 declaration stays read-only for style",()=>{
    const game=example("games/origins")
    const context=example("contexts/origins-v4")
    const profile=example("profiles/legendas")
    const plan=resolveProfile(game,profile,r,context)
    assert.deepEqual(plan,example("runtime/origins-v4"))
    assert.equal(Object.keys(plan.settings).length,5)
    assert.deepEqual(confirm(game,profile,r,context,example("contexts/origins-v4-readback")),
        example("runtime/origins-v4-receipt"))
    assert.deepEqual(batman("origins").settings,{"origins.captionLanguage":1})
    context.mods.push("helenhook-origins-pack03")
    assert.throws(()=>resolveProfile(game,profile,r,context),/overlapping overrides/)
})
test("Knight movie captions have no speaker mapping or gameplay write",()=>{
    const game=example("games/knight"), req=example("profiles/filmes-pt"), ctx=example("contexts/knight-movies")
    const plan=resolveProfile(game,req,r,ctx)
    assert.equal(plan.ready,true)
    assert.deepEqual(plan.settings,{"knight.captionLanguage":1,"knight.size":2,"knight.background":4})
    for (const invalid of [{...ctx,mode:"single_player"},{...ctx,mods:[]},example("contexts/knight-preview")]) {
        assert.deepEqual(resolveProfile(game,req,r,invalid).settings,{})
    }
    assert.equal(resolveProfile(game,example("profiles/legendas"),r,ctx).ready,false)
})
test("Knight gameplay settings require the English HUD and declare incomplete dialogue coverage",()=>{
    const game=example("games/knight"), req=example("profiles/legendas"), ctx=example("contexts/knight-gameplay")
    const plan=resolveProfile(game,req,r,ctx)
    assert.deepEqual(plan.settings,{"knight.colors":1,"knight.names":1,"knight.captionLanguage":1,"knight.background":3,"knight.size":2})
    assert.equal(plan.results["text.subtitle_language"].outcome,"partial")
    assert.equal(plan.results["text.subtitles"].outcome,"partial")
    for (const other of [{...ctx,language:"pt-BR"},{...ctx,mods:[]},{...ctx,mode:"movie"},example("contexts/knight-preview")]) {
        assert.deepEqual(resolveProfile(game,req,r,other).settings,{})
    }
    req.preferences["text.subtitle_language"].priority="required"
    assert.equal(resolveProfile(game,req,r,ctx).ready,false)
})
test("Knight x64 previews are explicitly scoped to the sample host",()=>{
    const demo=example("games/knight-preview")
    const context=example("contexts/knight-preview")
    const req=example("profiles/legendas")
    assert.deepEqual(resolveProfile(demo,req,r,context),example("runtime/knight-preview"))
    assert.deepEqual(resolveProfile(demo,example("profiles/preview-en"),r,context),example("runtime/knight-preview-en"))
    assert.deepEqual(resolveProfile(example("games/knight"),req,r,context).settings,{})
    assert.deepEqual(resolveProfile(demo,req,r,{...context,mode:"single_player"}).settings,{})
    const noSpeaker=example("profiles/legendas")
    noSpeaker.preferences["text.speaker_names"]=false
    delete noSpeaker.preferences["text.speaker_colors"]
    const hidden=resolveProfile(demo,noSpeaker,r,context)
    assert.equal(hidden.settings["knight.names"],0)
    assert.equal(hidden.settings["knight.colors"],undefined)
})
test("dependency cycles, conflicts and native key collisions block dependent writes",()=>{
    const g=example("games/asylum"),p=example("profiles/legendas"),c=example("contexts/asylum")
    const f=g.overrides[0].features
    f["text.subtitles"].dependencies=[{feature:"text.speaker_names",equals:true}]
    assert.equal(resolveProfile(g,p,r,c).settings["caption.enabled"],undefined)
    delete f["text.subtitles"].dependencies
    f["text.subtitles"].conflicts=[{feature:"text.speaker_names",equals:true}]
    assert.equal(resolveProfile(g,p,r,c).settings["caption.colors"],undefined)
    delete f["text.subtitles"].conflicts
    f["text.speaker_names"].target="caption.enabled"
    assert.equal(resolveProfile(g,p,r,c).results["text.subtitles"].reason,"target-collision")
})
test("partial support, missing evidence, duplicate points, invalid defaults and units",()=>{
    const g=example("hypothetical/percent"),p=example("profiles/movimento")
    const cap=g.features["camera.shake"]
    cap.status="partial"
    assert.throws(()=>validate("manifest",g,r))
    cap.note="Only cutscenes"
    assert.equal(resolveProfile(g,p,r).ready,false)
    g.provenance="observed"
    assert.throws(()=>validate("manifest",g,r),/evidence/)
    g.sources=["fixture"]
    cap.configuration.default=101
    assert.throws(()=>validate("manifest",g,r),/default/)
    delete cap.configuration.default
    cap.mapping.points.push({intent:.25,native:15})
    assert.throws(()=>validate("manifest",g,r),/nonmonotone/)
    cap.mapping={kind:"identity"}
    assert.throws(()=>validate("manifest",g,r),/identity/)
    assert.throws(()=>validate("configuration",{type:"duration"},r))
    assert.throws(()=>validate("configuration",{type:"integer",step:0},r))
    assert.throws(()=>validate("configuration",{type:"percentage",max:120},r))
})
test("a plan is not an applied receipt without matching readback",()=>{
    const g=example("games/origins"),p=example("profiles/legendas"),c=example("contexts/origins")
    assert.throws(()=>confirm(g,p,r,c,{}),/mismatch/)
    assert.throws(()=>confirm(g,p,r,c,{"origins.captionLanguage":2}),/mismatch/)
    assert.equal(confirm(g,p,r,c,{"origins.captionLanguage":1},).phase,"applied")
    const plan=batman("origins")
    plan.settings.other=1
    assert.throws(()=>validate("runtime",plan,r),/unaccounted/)
})
test("registry docs are reproducible and v0.2 implementation metadata stays inert",()=>{
    assert.equal(reference(r),fs.readFileSync("docs/registry.md","utf8"))
    const legacy=read("legacy/0.2/control-resonant.json")
    legacy.features["audio.mono"]={status:"supported",implementation:"system"}
    assert.equal(migrate(legacy,r).features["audio.mono"].implementation,"system")
})
const domains=[
    [{type:"boolean"},false,0],[{type:"integer",min:1,step:2},3,2],
    [{type:"float",step:.1},.3,.31],[{type:"enum",options:["a","b"]},"a","c"],
    [{type:"range"},[1,2],[3,1]],[{type:"multiplier",min:0},1.25,-1],
    [{type:"duration",unit:"ms"},12,-1],[{type:"percentage"},50,101],
    [{type:"color"},"#ff00ff80","pink"],[{type:"vector",dimensions:2},[0,1],[0]],
    [{type:"curve"},[[0,1],[1,0]],[[1,1],[1,0]]],
    [{type:"binding"},{device:"pad",control:"X"},{device:"pad"}],
    [{type:"flags",options:["left","right"]},["left"],["left","left"]],
    [{type:"preset",options:["A"]},"A",true],
    [{type:"object",constraints:[{kind:"requiredKey",value:"x"}]},{x:1},{}],
    [{type:"array",constraints:[{kind:"maxItems",value:2}]},[1,2],[1,2,3]]
]
for(const [config,good,bad] of domains) test("domain "+config.type,()=>{
    validate("configuration",{...config,default:good},r)
    assert.throws(()=>validate("configuration",{...config,default:bad},r))
})
test("roundoff at a whole native tick does not lose an exact portable match",()=>{
    const plan=shake("percent",0.29)
    assert.equal(plan.settings.CameraShake,29)
    assert.equal(plan.ready,true)
})
test("impossible domains fail without requiring a sample default",()=>{
    for(const c of [{type:"duration",unit:"ms",max:-1},{type:"percentage",min:120},
        {type:"array",constraints:[{kind:"minItems",value:2},{kind:"maxItems",value:1}]},
        {type:"enum",options:[4],constraints:[{kind:"minLength",value:1}]}]) {
        assert.throws(()=>validate("configuration",c,r))
    }
})
test("runtime needs evidence, matching values and a verified, nonempty receipt",()=>{
    const plan=batman("origins")
    plan.results["text.speaker_names"].confidence="low"
    assert.throws(()=>validate("runtime",plan,r))
    const partial=batman("asylum")
    partial.results["text.subtitle_language"].matched="en"
    assert.throws(()=>validate("runtime",partial,r))
    assert.deepEqual(confirm(example("games/origins"),example("profiles/legendas"),r,
        example("contexts/origins"),example("contexts/origins-readback")),example("runtime/origins-readback"))
    assert.throws(()=>confirm(example("games/knight"),profile("text.subtitles",true),r,{},{}))
})

test("graphics menu, live application and preview are independent observations",()=>{
    const game=example("games/asylum"), prefs=example("profiles/graficos")
    const ctx=example("contexts/asylum-graphics")
    const absent=resolveProfile(game,prefs,r,{mods:[],language:"en"})
    assert.equal(absent.ready,false)
    for(const result of Object.values(absent.results)) assert.equal(result.outcome,"unknown")
    const plan=resolveProfile(game,prefs,r,ctx)
    assert.equal(plan.ready,true)
    assert.equal(plan.results["graphics.in_game_menu"].outcome,"met")
    assert.equal(plan.results["graphics.apply_without_restart"].outcome,"partial")
    assert.equal(plan.results["graphics.screenshot_comparison"].outcome,"unknown")
    assert.deepEqual({...plan.settings},{})
    prefs.preferences["graphics.apply_without_restart"]={priority:"required",value:true}
    assert.equal(resolveProfile(game,prefs,r,ctx).ready,false)
    assert.throws(()=>validate("preferences",{...prefs,registryVersion:"0.3.0"},r),/registry version mismatch/)
})

test("the 0.4 catalog keeps every published 0.3 definition intact",()=>{
    const prior=registry("legacy/0.3/features.json")
    for(const [key,value] of Object.entries(prior.features)) assert.deepEqual(r.features[key],value)
    assert.equal(Object.keys(r.features).length,Object.keys(prior.features).length+3)
})

test("the AA comparison package covers selected rows only and cannot promise a complete comparison",()=>{
    const game=example("games/asylum"),ctx=example("contexts/asylum-comparisons")
    const key="graphics.screenshot_comparison"
    const plan=resolveProfile(game,profile(key,true,"required"),r,ctx)
    assert.equal(plan.results[key].outcome,"partial")
    assert.equal(plan.ready,false)
    assert.equal(compare([game],r,ctx,[key])[0].games[0].status,"partial")
    assert.equal(compare([game],r,{language:"en",mods:[ctx.mods[1]]},[key])[0].games[0].status,"unknown")
    assert.equal(compare([game],r,{...ctx,language:"pt-BR"},[key])[0].games[0].status,"unknown")
    assert.throws(()=>resolveProfile(game,profile(key,1),r,ctx),/invalid portable value/)
})
