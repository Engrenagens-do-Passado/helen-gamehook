const vm=require("node:vm")
const fs=require("node:fs")
const path=require("node:path")
const ts=require("typescript")
const assert=require("node:assert/strict")
const {read,registry}=require("../dist/validate")
const {resolveProfile}=require("../dist/resolver")
const {spawnSync}=require("node:child_process")

/** @brief Exercise the compiled bridge with the CLI's actual files and reject unexpected exit codes. */
function bridge(args,expect=true) {
    const run=spawnSync("dotnet",[process.argv[2],...args],{encoding:"utf8"})
    if (run.error) throw run.error
    assert.equal(run.status,expect?0:1,run.stderr)
    return expect?JSON.parse(run.stdout):null
}

if (!process.argv[2]||!process.argv[3]) throw new Error("Usage: npm run integration -- ADAPTER_DLL HELENHOOK_ROOT")
const profile=read("examples/profiles/legendas.json")
const catalog=registry()
for (const name of ["origins","asylum","city-preview"]) {
    const checked=resolveProfile(read("examples/games/"+name+".json"),profile,catalog,read("examples/contexts/"+name+".json"))
    assert.deepEqual(checked,read("examples/runtime/"+name+".json"))
}
const city=bridge(["city-preview","examples/runtime/city-preview.json","examples/contexts/city-preview-en-readback.json"])
assert.deepEqual(city,read("examples/contexts/city-preview-ptbr-readback.json"))
const unchanged=bridge(["city-preview","examples/runtime/city-preview.json","tests/origins-current.json"])
assert.deepEqual(unchanged,{...read("tests/origins-current.json"),...city})
bridge(["city-preview","examples/runtime/asylum.json","tests/origins-current.json"],false)
bridge(["city-preview","examples/runtime/city-preview-en-receipt.json","tests/origins-current.json"],false)
console.log("PASS: City preview matches the five PT-BR settings read back on Proton.")
const props=bridge(["origins","examples/runtime/origins.json","tests/origins-current.json"])
const v4=bridge(["origins","examples/runtime/origins-v4.json","tests/origins-current.json"])
assert.deepEqual(v4,{...props,"origins.size":2,"origins.names":1,"origins.colors":1,"origins.background":3})
const knight=bridge(["knight-preview","examples/runtime/knight-preview.json"])
assert.deepEqual(knight,{"knight.captionLanguage":1,"knight.size":2,"knight.names":1,"knight.colors":1,"knight.background":3})
bridge(["knight-preview","examples/runtime/city-preview.json"],false)
bridge(["origins","examples/runtime/knight-preview.json","tests/origins-current.json"],false)
console.log("PASS: Origins v4 and Knight x64 preserve the same five choices and reject wrong plans.")
assert.deepEqual(props,{"origins.hudLanguage":2,"origins.captionLanguage":1,"test.preserved":42})
bridge(["asylum","examples/runtime/origins.json"],false)
bridge(["origins","examples/runtime/asylum.json","tests/origins-current.json"],false)
bridge(["origins","examples/runtime/origins.json","examples/contexts/origins.json"],false)
const changes=bridge(["asylum","examples/runtime/asylum.json"])
const source=path.resolve(process.argv[3],"games/HelenBatmanAA/scripts")
const scripts=["policies/SubtitlePolicy.ts","live-subtitles/SubtitleEvents.ts","live-subtitles/handler.ts"]
const code=scripts.map(file=>fs.readFileSync(path.join(source,file),"utf8")).join("\n")
let handler
const context=vm.createContext({helen:{onEvent(fn){handler=fn}}})
vm.runInContext(ts.transpileModule(code,{compilerOptions:{target:ts.ScriptTarget.ES2022,module:ts.ModuleKind.None}}).outputText,
    context,{timeout:1500})
const proposals={}
for (const change of changes) proposals[change.eventId]=Array.from(handler(change.eventId,change.values))
assert.deepEqual(proposals,{23:[7,2],41:[1],42:[1],43:[1],44:[3]})
console.log("PASS: Origins output preserved unrelated keys. Asylum handler accepted events 23, 41, 42, 43 and 44.")
