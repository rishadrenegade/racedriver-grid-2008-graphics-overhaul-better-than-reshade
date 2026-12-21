const fs = require('fs'),vm=require('vm'), assert=require('assert')
const html=fs.readFileSync('index.html','utf8'), body=html.split('<script>')[1].split('</script>')[0]
function el(){return {children:[],parentElement:{},setAttribute(k,v){this[k]=v},appendChild(c){this.children.push(c)},closest(){return this},querySelector(){return this}}}
const m={};let keypress;const document={getElementById:id=>m[id]??(m[id]=el()),createElement:el,addEventListener:(k,f)=>keypress=f}
vm.runInNewContext(body,{document})
for (let n=0;n<7;n++){
 assert.equal(m.nav.children.filter(a=>a["aria-pressed"]==="true").length,1)
 assert.equal(m.nav.children[n]["aria-pressed"],"true")
 for (const t of [m.a,m.b]) {assert(fs.existsSync(t.src));assert.equal(t.parentElement.href,t.src)}
 keypress({key:"ArrowRight"})
}
assert.equal(m.count.textContent,"01 / 07");m.prev.onclick(); assert.equal(m.count.textContent,"07 / 07"); m.nav.children[3].onclick();assert.equal(m.count.textContent,"04 / 07")
console.log('Gallery controls and all media paths OK')
